#ifndef LITRA_LDCP_DATA_SESSION_H_
#define LITRA_LDCP_DATA_SESSION_H_

#include "litra/ldcp/address.h"
#include "litra/ldcp/data/transport.h"

#include <deque>
#include <set>

namespace litra
{
namespace ldcp
{
namespace data
{

class Session
{
public:
  class DispatcherBase;

public:
  Session();

  void registerDispatcher(DispatcherBase* dispatcher);

  std::error_code open(Address remote_address, Address local_address);
  void close();

  void setTimeout(int timeout_ms);

private:
  void handleRxPacket(std::set<DispatcherBase*> dispatchers, std::vector<uint8_t>&& packet);
  void handleError(std::set<DispatcherBase*> dispatchers, std::error_code error_code);

private:
  static const int kDefaultTimeoutMs = 3000;

private:
  std::vector<DispatcherBase*> dispatchers_;
  std::vector<std::unique_ptr<Transport>> transports_;
  int timeout_ms_;
};

class Session::DispatcherBase
{
public:
  DispatcherBase(const std::string& id, int port);
  virtual ~DispatcherBase() = default;

  const std::string& id() const;
  int port() const;

  virtual bool matchPacket(const std::vector<uint8_t>& packet) = 0;
  virtual bool validatePacket(const std::vector<uint8_t>& packet) = 0;
  void dispatchPacket(std::vector<uint8_t>&& packet);
  void notifyError(std::error_code error_code);

  void setTimeout(int timeout_ms);
  std::error_code receivePacket(std::vector<uint8_t>& packet);

private:
  static const int kPacketQueueLengthMax = 32;

private:
  std::string id_;
  int port_;

  int timeout_ms_;

  std::deque<std::vector<uint8_t>> packet_queue_;
  std::mutex packet_queue_mutex_;
  std::condition_variable packet_queue_cv_;

  std::error_code error_;
};

}
}
}

#endif
