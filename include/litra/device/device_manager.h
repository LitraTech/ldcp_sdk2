#ifndef LITRA_DEVICE_DEVICE_MANAGER_H_
#define LITRA_DEVICE_DEVICE_MANAGER_H_

#include "litra/ldcp/address.h"

#include <functional>
#include <list>
#include <map>
#include <vector>

namespace litra
{
namespace device
{

enum class DeviceEvent
{
  kOnline, kOffline
};

struct DeviceInfo
{
  std::string id;
  ldcp::Address address;
  std::map<std::string, std::string> metadata;
};

typedef std::function<void(DeviceEvent, const DeviceInfo&)> DeviceEventCallback;
typedef std::list<DeviceEventCallback>::iterator DeviceEventCallbackHandle;

class DeviceManager
{
public:
  static DeviceManager* instance();

public:
  virtual ~DeviceManager() = default;

  virtual DeviceEventCallbackHandle registerCallback(DeviceEventCallback callback) = 0;
  virtual void unregisterCallback(DeviceEventCallbackHandle handle) = 0;

  virtual bool startMonitoring() = 0;
  virtual void stopMonitoring() = 0;

  virtual std::vector<DeviceInfo> listActiveDevices() = 0;
};

}
}

#endif
