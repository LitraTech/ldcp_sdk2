#ifndef LITRA_DEVICE_DEVICE_NOTIFIER_H_
#define LITRA_DEVICE_DEVICE_NOTIFIER_H_

#include <functional>

#include "litra/device/device_manager.h"

namespace litra
{
namespace device
{

class DeviceNotifier
{
  typedef std::function<void(const DeviceInfo& device_info)> DeviceOnlineCallback;
  typedef std::function<void(const std::string& id)> DeviceOfflineCallback;

public:
  static DeviceNotifier* instance();

public:
  virtual ~DeviceNotifier() = default;

  void setDeviceOnlineCallback(DeviceOnlineCallback callback);
  void setDeviceOfflineCallback(DeviceOfflineCallback callback);

  virtual bool start() = 0;
  virtual void stop() = 0;

protected:
  DeviceOnlineCallback device_online_callback_;
  DeviceOfflineCallback device_offline_callback_;
};

}
}

#endif
