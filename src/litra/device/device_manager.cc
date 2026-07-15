#include "litra/device/device_manager.h"
#include "litra/device/device_notifier.h"

#include <algorithm>
#include <memory>
#include <mutex>

namespace litra
{
namespace device
{

class DeviceManagerImpl : public DeviceManager
{
public:
  DeviceManagerImpl();

  DeviceEventCallbackHandle registerCallback(DeviceEventCallback callback) override;
  void unregisterCallback(DeviceEventCallbackHandle handle) override;

  bool startMonitoring() override;
  void stopMonitoring() override;

  std::vector<DeviceInfo> listActiveDevices() override;

private:
  void handleDeviceOnline(const DeviceInfo& device_info);
  void handleDeviceOffline(const std::string& id);

private:
  DeviceNotifier* device_notifier_;
  std::list<DeviceEventCallback> device_event_callbacks_;
  std::mutex callback_list_mutex_;
  std::vector<DeviceInfo> active_devices_;
  std::mutex device_list_mutex_;
};

DeviceManagerImpl::DeviceManagerImpl()
  : device_notifier_(DeviceNotifier::instance())
{
}

DeviceEventCallbackHandle DeviceManagerImpl::registerCallback(DeviceEventCallback callback)
{
  std::lock_guard<std::mutex> callback_list_lock(callback_list_mutex_);
  device_event_callbacks_.push_back(callback);
  return --device_event_callbacks_.end();
}

void DeviceManagerImpl::unregisterCallback(DeviceEventCallbackHandle handle)
{
  std::lock_guard<std::mutex> callback_list_lock(callback_list_mutex_);
  device_event_callbacks_.erase(handle);
}

bool DeviceManagerImpl::startMonitoring()
{
  device_notifier_->setDeviceOnlineCallback(
    std::bind(&DeviceManagerImpl::handleDeviceOnline, this, std::placeholders::_1)
  );
  device_notifier_->setDeviceOfflineCallback(
    std::bind(&DeviceManagerImpl::handleDeviceOffline, this, std::placeholders::_1)
  );
  return device_notifier_->start();
}

void DeviceManagerImpl::stopMonitoring()
{
  device_notifier_->stop();
}

std::vector<DeviceInfo> DeviceManagerImpl::listActiveDevices()
{
  std::lock_guard<std::mutex> device_list_lock(device_list_mutex_);
  return active_devices_;
}

void DeviceManagerImpl::handleDeviceOnline(const DeviceInfo& device_info)
{
  {
    std::lock_guard<std::mutex> device_list_lock(device_list_mutex_);
    active_devices_.push_back(device_info);
  }
  {
    std::lock_guard<std::mutex> callback_list_lock(callback_list_mutex_);
    for (const auto& callback : device_event_callbacks_)
      callback(DeviceEvent::kOnline, device_info);
  }
}

void DeviceManagerImpl::handleDeviceOffline(const std::string& id)
{
  std::unique_ptr<DeviceInfo> device_info;
  {
    std::lock_guard<std::mutex> device_list_lock(device_list_mutex_);
    auto position = std::find_if(
      active_devices_.begin(),
      active_devices_.end(),
      [&id](const DeviceInfo& entry) {
        return (entry.id == id);
      }
    );
    if (position != active_devices_.end()) {
      device_info.reset(new DeviceInfo(*position));
      active_devices_.erase(position);
    }
  }
  if (device_info) {
    std::lock_guard<std::mutex> callback_list_lock(callback_list_mutex_);
    for (const auto& callback : device_event_callbacks_)
      callback(DeviceEvent::kOffline, *device_info);
  }
}

DeviceManager* DeviceManager::instance()
{
  static DeviceManagerImpl instance;
  return &instance;
}

}
}
