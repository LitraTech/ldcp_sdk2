#include "litra/ldcp/common.h"
#include "litra/ldcp/data/transport.h"

#include <functional>

namespace litra
{
namespace ldcp
{
namespace data
{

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

void Transport::setRxPacketCallback(RxPacketCallback callback)
{
  rx_packet_callback_ = callback;
}

void Transport::setErrorCallback(ErrorCallback callback)
{
  error_callback_ = callback;
}

std::error_code Transport::open(Address remote_address, Address local_address)
{
  std::error_code error_code;

  try {
    socket_.open(asio::ip::udp::v4());
    socket_.set_option(asio::ip::udp::socket::reuse_address(true));

#ifdef  __linux__
    asio::ip::udp::endpoint local_endpoint(
      asio::ip::make_address(local_address.ip()),
      local_address.port()
    );
#elif _WIN32
    asio::ip::udp::endpoint local_endpoint(
      asio::ip::address_v4::any(),
      local_address.port()
    );
#endif
    socket_.bind(local_endpoint);

    asio::ip::udp::endpoint remote_endpoint(
      asio::ip::make_address(remote_address.ip()),
      remote_address.port()
    );
    socket_.connect(remote_endpoint);

    socket_.async_receive(
      asio::buffer(rx_packet_buffer_),
      std::bind(&Transport::handleRxPacket,
        this, std::placeholders::_1, std::placeholders::_2)
    );
  }
  catch (const asio::system_error& system_error) {
    try {
      socket_.close();
    }
    catch (...) {
    }
    error_code = static_cast<TransportError>(system_error.code().value());
  }

  return error_code;
}

void Transport::close()
{
  auto close_ = [&] {
    if (socket_.is_open()) {
      try {
        socket_.close();
      }
      catch (...) {
      }
    }

    rx_packet_callback_ = nullptr;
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

void Transport::handleRxPacket(asio::error_code error, size_t bytes_transferred)
{
  if (!error) {
    if (bytes_transferred > 0) {
      if (rx_packet_callback_) {
        std::vector<uint8_t> packet(
          rx_packet_buffer_.data(),
          rx_packet_buffer_.data() + bytes_transferred
        );
        rx_packet_callback_(std::move(packet));
      }
    }
    socket_.async_receive(
      asio::buffer(rx_packet_buffer_),
      std::bind(&Transport::handleRxPacket,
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
