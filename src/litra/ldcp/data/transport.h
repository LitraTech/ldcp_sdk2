#ifndef LITRA_LDCP_DATA_TRANSPORT_H_
#define LITRA_LDCP_DATA_TRANSPORT_H_

#include "litra/ldcp/address.h"

#include "asio.hpp"

namespace litra
{
namespace ldcp
{
namespace data
{

class Transport
{
  typedef std::function<void(std::vector<uint8_t>&&)> RxPacketCallback;
  typedef std::function<void(std::error_code)> ErrorCallback;

public:
  Transport();
  ~Transport();

  void setRxPacketCallback(RxPacketCallback callback);
  void setErrorCallback(ErrorCallback callback);

  std::error_code open(Address remote_address, Address local_address);
  void close();

private:
  void handleRxPacket(asio::error_code error, size_t bytes_transferred);

private:
  const static int kPacketLengthMax = 65535;

private:
  std::thread worker_thread_;
  asio::io_service io_service_;
  asio::executor_work_guard<asio::io_context::executor_type> work_guard_;

  asio::ip::udp::socket socket_;
  std::array<uint8_t, kPacketLengthMax> rx_packet_buffer_;

  RxPacketCallback rx_packet_callback_;
  ErrorCallback error_callback_;
};

}
}
}

#endif
