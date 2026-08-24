#ifndef LITRA_DEVICE_C1_DEVICE_H_
#define LITRA_DEVICE_C1_DEVICE_H_

#include "litra/device/c1/data_types.h"
#include "litra/device/device_base.h"

namespace litra
{
namespace device
{
namespace c1
{

class Device : public DeviceBase
{
public:
  class Operations;
  class Properties;
  class Settings;

public:
  Device();
  ~Device();

  std::error_code open(ldcp::Address address) override;
  void close() override;

  Operations* operations();
  Properties* properties();
  Settings* settings();

private:
  class PointCloudDispatcher;
  class ImuDispatcher;

private:
  std::unique_ptr<Operations> operations_;
  std::unique_ptr<Properties> properties_;
  std::unique_ptr<Settings> settings_;
};

class Device::Operations : public DeviceBase::OperationsBase
{
  friend Device;

public:
  std::error_code startMeasurement();
  std::error_code stopMeasurement();
  std::error_code startStreaming();
  std::error_code stopStreaming();
  std::error_code startScanning();
  std::error_code stopScanning();
  std::error_code readTimestamp(unsigned long long& timestamp);
  std::error_code resetTimestamp();
  void reboot(BootMode boot_mode = BootMode::kNormal);

  std::error_code receivePointCloudPacket(PointCloudPacket& packet);
  std::error_code receiveImuPacket(ImuPacket& packet);

protected:
  Operations(std::unique_ptr<ldcp::control::Session>& control_channel,
    std::unique_ptr<ldcp::data::Session>& data_channel);

private:
  std::unique_ptr<PointCloudDispatcher> point_cloud_dispatcher_;
  std::unique_ptr<ImuDispatcher> imu_dispatcher_;
};

class Device::Properties : public DeviceBase::PropertiesBase
{
  friend Device;

public:
  static const std::string kDeviceBootMode;
  static const std::string kIdentityModelName;
  static const std::string kIdentitySerialNumber;
  static const std::string kIdentityLotNumber;
  static const std::string kVersionFirmware;
  static const std::string kVersionHardware;

protected:
  Properties(std::unique_ptr<ldcp::control::Session>& control_channel);
};

class Device::Settings : public DeviceBase::SettingsBase
{
  friend Device;

public:
  static const std::string kConnectivityEthernetIpv4Address;
  static const std::string kConnectivityEthernetIpv4Subnet;
  static const std::string kConnectivityEthernetIpv4Gateway;
  static const std::string kTransportEthernetDataChannelTargetAddress;
  static const std::string kTransportEthernetDataChannelTargetPortPointCloud;
  static const std::string kTransportEthernetDataChannelTargetPortImu;

protected:
  Settings(std::unique_ptr<ldcp::control::Session>& control_channel);
};

}
}
}

#endif
