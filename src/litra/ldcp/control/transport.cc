#include "litra/ldcp/common.h"
#include "litra/ldcp/control/transport.h"

#ifdef _WIN32
#include <mstcpip.h>
#include <WinSock2.h>
#endif

#include <functional>

namespace litra
{
namespace ldcp
{
namespace control
{

typedef asio::buffers_iterator<asio::const_buffers_1> iterator;

std::pair<iterator, bool> MatchDelimiter(iterator begin, iterator end)
{
  iterator iter = begin;
  while (iter != end && (*iter != '\r' && *iter != '\n'))
    iter++;
  if (iter == end)
    return std::make_pair(iter, false);
  else {
    do {
      iter++;
    }
    while (iter != end && (*iter == '\r' || *iter == '\n'));
    return std::make_pair(iter, true);
  }
}

Transport::Transport()
  : work_guard_(asio::make_work_guard(io_service_))
  , socket_(io_service_)
{
  worker_thread_ = std::thread([&] {
    io_service_.run();
  });
}

Transport::~Transport()
{
  close();
  work_guard_.reset();
  worker_thread_.join();
}

void Transport::setRxMessageCallback(RxMessageCallback callback)
{
  rx_message_callback_ = callback;
}

void Transport::setErrorCallback(ErrorCallback callback)
{
  error_callback_ = callback;
}

std::error_code Transport::open(Address peer_addr, int timeout_ms)
{
  std::error_code error_code = asio::error::would_block;

  std::mutex mutex;
  std::unique_lock<std::mutex> unique_lock(mutex);
  std::condition_variable condition_variable;

  asio::steady_timer timer(io_service_);
  timer.expires_at(
    timeout_ms >= 0 ?
      asio::steady_timer::clock_type::now() + std::chrono::milliseconds(timeout_ms) :
      asio::steady_timer::time_point::max()
  );

  bool handlers_completed = false;

  socket_.async_connect(
    asio::ip::tcp::endpoint(
      asio::ip::address::from_string(peer_addr.ip()),
      peer_addr.port()
    ),
    [&](asio::error_code error) {
      std::lock_guard<std::mutex> lock_guard(mutex);
      if (error_code == asio::error::would_block) {
        if (error)
          error_code = static_cast<TransportError>(error.value());
        else {
          error_code.clear();

#ifdef __linux__
          socket_.set_option(asio::socket_base::keep_alive(true));
          socket_.set_option(asio::detail::socket_option::integer<SOL_TCP, TCP_KEEPIDLE>(2));
          socket_.set_option(asio::detail::socket_option::integer<SOL_TCP, TCP_KEEPINTVL>(2));
          socket_.set_option(asio::detail::socket_option::integer<SOL_TCP, TCP_KEEPCNT>(8));
#elif _WIN32
          tcp_keepalive keepalive = { 1, 1500, 1500 };
          DWORD result = 0;
          WSAIoctl(socket_.native_handle(), SIO_KEEPALIVE_VALS,
            &keepalive, sizeof(keepalive), NULL, 0, &result, NULL, NULL);
#endif
          asio::async_read_until(
            socket_,
            rx_message_buffer_,
            MatchDelimiter,
            std::bind(&Transport::handleRxMessage,
              this, std::placeholders::_1, std::placeholders::_2)
          );
        }
        timer.cancel();
      }
      else {
        handlers_completed = true;
        condition_variable.notify_all();
      }
  });

  timer.async_wait([&](asio::error_code error) {
    std::lock_guard<std::mutex> lock_guard(mutex);
    if (error_code == asio::error::would_block) {
      error_code = asio::error::timed_out;
      socket_.cancel();
    }
    else {
      handlers_completed = true;
      condition_variable.notify_all();
    }
  });

  condition_variable.wait(unique_lock, [&]() {
    return handlers_completed;
  });

  if (error_code)
    socket_.close();

  return error_code;
}

void Transport::close()
{
  auto close_ = [&] {
    if (socket_.is_open()) {
      try {
        socket_.shutdown(asio::ip::tcp::socket::shutdown_both);
        socket_.close();
      }
      catch (...) {
      }
    }

    rx_message_buffer_.consume(rx_message_buffer_.size());
    tx_message_queue_.clear();

    rx_message_callback_ = nullptr;
    error_callback_ = nullptr;
  };

  if (std::this_thread::get_id() == worker_thread_.get_id())
    close_();
  else {
    std::promise<void> close_completion;
    io_service_.post([&] {
      close_();
      close_completion.set_value();
    });
    close_completion.get_future().wait();
  }
}

void Transport::transmitMessage(std::string&& message)
{
  if (message.length() > kMessageLengthMax) {
    io_service_.dispatch([&] {
      if (error_callback_)
        error_callback_(ProtocolError::kInvalidRequest);
    });
  }
  else {
    std::shared_ptr<std::string> _message = std::make_shared<std::string>(message);
    io_service_.dispatch([this, _message]() {
      bool tx_in_progress = !tx_message_queue_.empty();
      tx_message_queue_.push_back(std::move(*_message));
      if (!tx_in_progress) {
        asio::async_write(
          socket_,
          asio::buffer(tx_message_queue_.front()),
          std::bind(&Transport::handleTxMessage,
            this, std::placeholders::_1, std::placeholders::_2)
        );
      }
    });
  }
}

void Transport::handleTxMessage(asio::error_code error, size_t)
{
  if (!error) {
    tx_message_queue_.pop_front();
    if (!tx_message_queue_.empty()) {
      asio::async_write(
        socket_,
        asio::buffer(tx_message_queue_.front()),
        std::bind(&Transport::handleTxMessage,
          this, std::placeholders::_1, std::placeholders::_2)
      );
    }
  }
  else {
    if (error != asio::error::operation_aborted && error_callback_)
      error_callback_(static_cast<TransportError>(error.value()));
  }
}

void Transport::handleRxMessage(asio::error_code error, size_t bytes_transferred)
{
  if (!error) {
    if (rx_message_callback_) {
      std::string message(
        asio::buffers_begin(rx_message_buffer_.data()),
        asio::buffers_begin(rx_message_buffer_.data()) + bytes_transferred
      );
      message.erase(
        std::find_if(message.rbegin(), message.rend(), [](char c) {
          return !(c == '\r' || c == '\n');
        }).base(),
        message.end()
      );
      if (message.length() > 0)
        rx_message_callback_(message);
    }
    rx_message_buffer_.consume(bytes_transferred);
    asio::async_read_until(
      socket_,
      rx_message_buffer_,
      MatchDelimiter,
      std::bind(&Transport::handleRxMessage,
        this, std::placeholders::_1, std::placeholders::_2)
    );
  }
  else {
    if (error != asio::error::operation_aborted && error_callback_)
      error_callback_(static_cast<TransportError>(error.value()));
  }
}

}
}
}
