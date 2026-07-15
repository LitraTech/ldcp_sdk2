#include "litra/ldcp/common.h"
#include "litra/ldcp/data/session.h"

#include <functional>
#include <map>

namespace litra
{
namespace ldcp
{
namespace data
{

Session::Session()
  : timeout_ms_(kDefaultTimeoutMs)
{
}

void Session::registerDispatcher(DispatcherBase* dispatcher)
{
  assert(std::find(dispatchers_.begin(), dispatchers_.end(), dispatcher) == dispatchers_.end());
  dispatcher->setTimeout(timeout_ms_);
  dispatchers_.push_back(dispatcher);
}

std::error_code Session::open(Address remote_address, Address local_address)
{
  std::error_code error_code;

  std::map<int, std::set<DispatcherBase*>> port_dispatchers_map;
  for (DispatcherBase* dispatcher : dispatchers_)
    port_dispatchers_map[dispatcher->port()].insert(dispatcher);

  for (const auto& pair : port_dispatchers_map) {
    std::unique_ptr<Transport> transport(new Transport);

    transport->setRxPacketCallback(
      std::bind(&Session::handleRxPacket, this, pair.second, std::placeholders::_1)
    );
    transport->setErrorCallback(
      std::bind(&Session::handleError, this, pair.second, std::placeholders::_1)
    );

    Address _remote_address(remote_address.ip(), pair.first);
    Address _local_address(local_address.ip(), pair.first);
    error_code = transport->open(_remote_address, _local_address);
    if (error_code)
      break;

    transports_.push_back(std::move(transport));
  }

  if (error_code)
    close();

  return error_code;
}

void Session::close()
{
  for (size_t i = 0; i < transports_.size(); i++)
    transports_[i]->close();
  transports_.clear();
  dispatchers_.clear();
  timeout_ms_ = kDefaultTimeoutMs;
}

void Session::setTimeout(int timeout_ms)
{
  timeout_ms_ = timeout_ms;
  for (DispatcherBase* dispatcher : dispatchers_)
    dispatcher->setTimeout(timeout_ms);
}

void Session::handleRxPacket(std::set<DispatcherBase*> dispatchers,
  std::vector<uint8_t>&& packet)
{
  for (auto dispatcher : dispatchers) {
    if (dispatcher->matchPacket(packet)) {
      dispatcher->dispatchPacket(std::move(packet));
      break;
    }
  }
}

void Session::handleError(std::set<DispatcherBase*> dispatchers,
  std::error_code error_code)
{
  for (auto dispatcher : dispatchers)
    dispatcher->notifyError(error_code);
}

Session::DispatcherBase::DispatcherBase(const std::string& id, int port)
  : id_(id)
  , port_(port)
  , timeout_ms_(-1)
{
}

const std::string& Session::DispatcherBase::id() const
{
  return id_;
}

int Session::DispatcherBase::port() const
{
  return port_;
}

void Session::DispatcherBase::dispatchPacket(std::vector<uint8_t>&& packet)
{
  if (validatePacket(packet)) {
    std::lock_guard<std::mutex> packet_queue_lock(packet_queue_mutex_);
    if (packet_queue_.size() == kPacketQueueLengthMax)
      packet_queue_.pop_front();
    packet_queue_.push_back(std::move(packet));
    packet_queue_cv_.notify_one();
  }
}

void Session::DispatcherBase::notifyError(std::error_code error_code)
{
  std::lock_guard<std::mutex> packet_queue_lock(packet_queue_mutex_);
  error_ = error_code;
  packet_queue_cv_.notify_all();
}

void Session::DispatcherBase::setTimeout(int timeout_ms)
{
  timeout_ms_ = timeout_ms;
}

std::error_code Session::DispatcherBase::receivePacket(std::vector<uint8_t>& packet)
{
  std::unique_lock<std::mutex> packet_queue_lock(packet_queue_mutex_);
  bool error_occurred = false, packet_available = false;
  bool wait_result = packet_queue_cv_.wait_until(
    packet_queue_lock,
    timeout_ms_ >= 0 ?
      std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms_) :
      std::chrono::steady_clock::time_point::max(),
    [&]() {
      error_occurred = static_cast<bool>(error_);
      packet_available = (packet_queue_.size() > 0);
      return (error_occurred || packet_available);
    }
  );

  if (wait_result) {
    if (error_occurred)
      return error_;
    else {
      packet = std::move(packet_queue_.front());
      packet_queue_.pop_front();
      return {};
    }
  }
  else
    return ProtocolError::kTimedOut;
}

}
}
}
