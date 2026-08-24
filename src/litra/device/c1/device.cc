#include "litra/device/c1/device.h"
#include "litra/device/utility.h"

#include "litra/ldcp/control/session.h"
#include "litra/ldcp/data/session.h"

namespace litra
{
namespace device
{
namespace c1
{

class Device::PointCloudDispatcher : public ldcp::data::Session::DispatcherBase
{
public:
  PointCloudDispatcher(const std::string& id, int port);

  bool matchPacket(const std::vector<uint8_t>& packet) override;
  bool validatePacket(const std::vector<uint8_t>& packet) override;
};

Device::PointCloudDispatcher::PointCloudDispatcher(const std::string& id, int port)
  : ldcp::data::Session::DispatcherBase(id, port)
{
}

bool Device::PointCloudDispatcher::matchPacket(const std::vector<uint8_t>& packet)
{
  return true;
}

bool Device::PointCloudDispatcher::validatePacket(const std::vector<uint8_t>& packet)
{
  if (packet.size() < sizeof(PointCloudPacket::Header))
    return false;

  PointCloudPacket::Header* packet_header = const_cast<PointCloudPacket::Header*>(
    reinterpret_cast<const PointCloudPacket::Header*>(packet.data()));
  uint16_t expected_checksum = packet_header->checksum;
  packet_header->checksum = 0;
  uint16_t actual_checksum = Crc16::calculate(packet.data(), packet.size());
  packet_header->checksum = expected_checksum;
  return (actual_checksum == expected_checksum);
}

class Device::ImuDispatcher : public ldcp::data::Session::DispatcherBase
{
public:
  ImuDispatcher(const std::string& id, int port);

  bool matchPacket(const std::vector<uint8_t>& packet) override;
  bool validatePacket(const std::vector<uint8_t>& packet) override;
};

Device::ImuDispatcher::ImuDispatcher(const std::string& id, int port)
  : ldcp::data::Session::DispatcherBase(id, port)
{
}

bool Device::ImuDispatcher::matchPacket(const std::vector<uint8_t>& packet)
{
  return true;
}

bool Device::ImuDispatcher::validatePacket(const std::vector<uint8_t>& packet)
{
  if (packet.size() < sizeof(ImuPacket::Header))
    return false;

  ImuPacket::Header* packet_header = const_cast<ImuPacket::Header*>(
    reinterpret_cast<const ImuPacket::Header*>(packet.data()));
  uint16_t expected_checksum = packet_header->checksum;
  packet_header->checksum = 0;
  uint16_t actual_checksum = Crc16::calculate(packet.data(), packet.size());
  packet_header->checksum = expected_checksum;
  return (actual_checksum == expected_checksum);
}

Device::Device()
  : operations_(new Operations(control_channel_, data_channel_))
  , properties_(new Properties(control_channel_))
  , settings_(new Settings(control_channel_))
{
}

Device::~Device() = default;

std::error_code Device::open(ldcp::Address address)
{
  std::error_code error_code;

  error_code = DeviceBase::open(address);
  if (!error_code) {
    std::string boot_mode;
    if (!(error_code = properties_->query(Properties::kDeviceBootMode, boot_mode))) {
      if (boot_mode == "normal") {
        std::string target_address;
        int target_port_point_cloud, target_port_imu;
        if (!(error_code = settings_->read(Settings::kTransportEthernetDataChannelTargetAddress, target_address)) &&
            !(error_code = settings_->read(Settings::kTransportEthernetDataChannelTargetPortPointCloud, target_port_point_cloud)) &&
            !(error_code = settings_->read(Settings::kTransportEthernetDataChannelTargetPortImu, target_port_imu))) {
          operations_->point_cloud_dispatcher_ = std::unique_ptr<PointCloudDispatcher>(
            new PointCloudDispatcher("point_cloud", target_port_point_cloud));
          operations_->imu_dispatcher_ = std::unique_ptr<ImuDispatcher>(
            new ImuDispatcher("imu", target_port_imu));
          data_channel_->registerDispatcher(operations_->point_cloud_dispatcher_.get());
          data_channel_->registerDispatcher(operations_->imu_dispatcher_.get());
          ldcp::Address remote_address(address.ip(), 0);
          ldcp::Address local_address(target_address, 0);
          error_code = data_channel_->open(remote_address, local_address);
        }
      }
    }
    if (error_code)
      control_channel_->close();
  }

  return error_code;
}

void Device::close()
{
  data_channel_->close();
  DeviceBase::close();
  operations_->point_cloud_dispatcher_ = nullptr;
  operations_->imu_dispatcher_ = nullptr;
}

Device::Operations* Device::operations()
{
  return operations_.get();
}

Device::Properties* Device::properties()
{
  return properties_.get();
}

Device::Settings* Device::settings()
{
  return settings_.get();
}

std::error_code Device::Operations::startMeasurement()
{
  rapidjson::Document request = control_channel_->createEmptyRequestObject(), response;
  request.AddMember("method", "scan/startMeasurement", request.GetAllocator());
  return control_channel_->executeCommand(request, response);
}

std::error_code Device::Operations::stopMeasurement()
{
  rapidjson::Document request = control_channel_->createEmptyRequestObject(), response;
  request.AddMember("method", "scan/stopMeasurement", request.GetAllocator());
  return control_channel_->executeCommand(request, response);
}

std::error_code Device::Operations::startStreaming()
{
  rapidjson::Document request = control_channel_->createEmptyRequestObject(), response;
  request.AddMember("method", "scan/startStreaming", request.GetAllocator());
  return control_channel_->executeCommand(request, response);
}

std::error_code Device::Operations::stopStreaming()
{
  rapidjson::Document request = control_channel_->createEmptyRequestObject(), response;
  request.AddMember("method", "scan/stopStreaming", request.GetAllocator());
  return control_channel_->executeCommand(request, response);
}

std::error_code Device::Operations::startScanning()
{
  rapidjson::Document request = control_channel_->createEmptyRequestObject(), response;
  request.AddMember("method", "scan/startScanning", request.GetAllocator());
  return control_channel_->executeCommand(request, response);
}

std::error_code Device::Operations::stopScanning()
{
  rapidjson::Document request = control_channel_->createEmptyRequestObject(), response;
  request.AddMember("method", "scan/stopScanning", request.GetAllocator());
  return control_channel_->executeCommand(request, response);
}

std::error_code Device::Operations::readTimestamp(unsigned long long& timestamp)
{
  rapidjson::Document request = control_channel_->createEmptyRequestObject(), response;
  request.AddMember("method", "device/readTimestamp", request.GetAllocator());
  std::error_code error_code = control_channel_->executeCommand(request, response);
  if (!error_code) {
    assert(response["result"].IsUint64());
    timestamp = response["result"].GetUint64();
  }
  return error_code;
}

std::error_code Device::Operations::resetTimestamp()
{
  rapidjson::Document request = control_channel_->createEmptyRequestObject(), response;
  request.AddMember("method", "device/resetTimestamp", request.GetAllocator());
  return control_channel_->executeCommand(request, response);
}

void Device::Operations::reboot(BootMode boot_mode)
{
  const char* _boot_mode = nullptr;
  switch (boot_mode) {
    case BootMode::kNormal: _boot_mode = "normal"; break;
    case BootMode::kMaintenance: _boot_mode = "maintenance"; break;
    default: assert(false);
  }
  rapidjson::Document request = control_channel_->createEmptyRequestObject();
  rapidjson::Document::AllocatorType& allocator = request.GetAllocator();
  request.AddMember("method", "device/reboot", allocator)
    .AddMember("params", rapidjson::Value().SetObject()
      .AddMember("bootMode", rapidjson::StringRef(_boot_mode), allocator), allocator);
  control_channel_->executeCommand(request);
}

std::error_code Device::Operations::receivePointCloudPacket(PointCloudPacket& packet)
{
  std::error_code error_code;

  std::vector<uint8_t> _packet;
  error_code = point_cloud_dispatcher_->receivePacket(_packet);
  if (!error_code)
    packet = PointCloudPacket(std::move(_packet));

  return error_code;
}

std::error_code Device::Operations::receiveImuPacket(ImuPacket& packet)
{
  std::error_code error_code;

  std::vector<uint8_t> _packet;
  error_code = imu_dispatcher_->receivePacket(_packet);
  if (!error_code)
    packet = ImuPacket(std::move(_packet));

  return error_code;
}

Device::Operations::Operations(std::unique_ptr<ldcp::control::Session>& control_channel,
  std::unique_ptr<ldcp::data::Session>& data_channel)
  : DeviceBase::OperationsBase(control_channel, data_channel)
  , point_cloud_dispatcher_(nullptr)
  , imu_dispatcher_(nullptr)
{
}

const std::string Device::Properties::kDeviceBootMode = "device.bootMode";
const std::string Device::Properties::kIdentityModelName = "identity.modelName";
const std::string Device::Properties::kIdentitySerialNumber = "identity.serialNumber";
const std::string Device::Properties::kIdentityLotNumber = "identity.lotNumber";
const std::string Device::Properties::kVersionFirmware = "version.firmware";
const std::string Device::Properties::kVersionHardware = "version.hardware";

Device::Properties::Properties(std::unique_ptr<ldcp::control::Session>& control_channel)
  : DeviceBase::PropertiesBase(control_channel)
{
}

const std::string Device::Settings::kConnectivityEthernetIpv4Address = "connectivity.ethernet.ipv4.address";
const std::string Device::Settings::kConnectivityEthernetIpv4Subnet = "connectivity.ethernet.ipv4.subnet";
const std::string Device::Settings::kConnectivityEthernetIpv4Gateway = "connectivity.ethernet.ipv4.gateway";
const std::string Device::Settings::kTransportEthernetDataChannelTargetAddress = "transport.ethernet.dataChannel.targetAddress";
const std::string Device::Settings::kTransportEthernetDataChannelTargetPortPointCloud = "transport.ethernet.dataChannel.targetPort.pointCloud";
const std::string Device::Settings::kTransportEthernetDataChannelTargetPortImu = "transport.ethernet.dataChannel.targetPort.imu";

Device::Settings::Settings(std::unique_ptr<ldcp::control::Session>& control_channel)
  : DeviceBase::SettingsBase(control_channel)
{
}

}
}
}
