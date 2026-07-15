#ifndef LITRA_LDCP_CONTROL_TRANSPORT_H_
#define LITRA_LDCP_CONTROL_TRANSPORT_H_

#include "litra/ldcp/address.h"

#include "asio.hpp"

#include <deque>

namespace litra
{
namespace ldcp
{
namespace control
{

class Transport
{
  typedef std::function<void(const std::string&)> RxMessageCallback;
  typedef std::function<void(std::error_code)> ErrorCallback;

public:
  Transport();
  ~Transport();

  void setRxMessageCallback(RxMessageCallback callback);
  void setErrorCallback(ErrorCallback callback);

  std::error_code open(Address peer_addr, int timeout_ms);
  void close();

  void transmitMessage(std::string&& message);

private:
  void handleTxMessage(asio::error_code error, size_t);
  void handleRxMessage(asio::error_code error, size_t bytes_transferred);

private:
  const static int kMessageLengthMax = 65535;

private:
  std::thread worker_thread_;
  asio::io_service io_service_;
  asio::executor_work_guard<asio::io_context::executor_type> work_guard_;

  asio::ip::tcp::socket socket_;
  asio::streambuf rx_message_buffer_;
  std::deque<std::string> tx_message_queue_;

  RxMessageCallback rx_message_callback_;
  ErrorCallback error_callback_;
};

}
}
}

#endif
