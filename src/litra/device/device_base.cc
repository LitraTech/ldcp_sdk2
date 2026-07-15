#include "litra/device/device_base.h"
#include "litra/device/utility.h"

#include "litra/ldcp/control/session.h"
#include "litra/ldcp/data/session.h"

namespace litra
{
namespace device
{

void DeviceBase::setTimeout(int timeout_ms)
{
  control_channel_->setTimeout(timeout_ms);
  data_channel_->setTimeout(timeout_ms);
}

std::error_code DeviceBase::open(ldcp::Address address)
{
  return control_channel_->open(address);
}

void DeviceBase::close()
{
  control_channel_->close();
}

DeviceBase::DeviceBase()
  : control_channel_(new ldcp::control::Session)
  , data_channel_(new ldcp::data::Session)
{
}

DeviceBase::~DeviceBase() = default;

std::error_code DeviceBase::OperationsBase::beginUpdate()
{
  rapidjson::Document request = control_channel_->createEmptyRequestObject(), response;
  request.AddMember("method", "firmware/beginUpdate", request.GetAllocator());
  return control_channel_->executeCommand(request, response);
}

std::error_code DeviceBase::OperationsBase::writeData(const uint8_t data[], int length)
{
  std::string encoded(Base64::encode(nullptr, length, nullptr), '\0');
  Base64::encode(data, length, &encoded[0]);

  rapidjson::Document request = control_channel_->createEmptyRequestObject(), response;
  rapidjson::Document::AllocatorType& allocator = request.GetAllocator();

  request.AddMember("method", "firmware/writeData", allocator)
    .AddMember("params", rapidjson::Value().SetObject()
      .AddMember("content", rapidjson::StringRef(encoded.c_str()), allocator), allocator);

  return control_channel_->executeCommand(request, response);
}

std::error_code DeviceBase::OperationsBase::endUpdate()
{
  rapidjson::Document request = control_channel_->createEmptyRequestObject(), response;
  request.AddMember("method", "firmware/endUpdate", request.GetAllocator());
  return control_channel_->executeCommand(request, response);
}

std::error_code DeviceBase::OperationsBase::verifyHash(const uint8_t expected[], bool& passed)
{
  const int kHashLength = 16;
  std::string encoded(Base64::encode(nullptr, kHashLength, nullptr), '\0');
  Base64::encode(expected, kHashLength, &encoded[0]);

  rapidjson::Document request = control_channel_->createEmptyRequestObject(), response;
  rapidjson::Document::AllocatorType& allocator = request.GetAllocator();

  request.AddMember("method", "firmware/verifyHash", allocator)
    .AddMember("params", rapidjson::Value().SetObject()
      .AddMember("expected", rapidjson::StringRef(encoded.c_str()), allocator), allocator);

  std::error_code error_code = control_channel_->executeCommand(request, response);

  if (!error_code)
    passed = response["result"].GetBool();

  return error_code;
}

std::error_code DeviceBase::OperationsBase::commitUpdate()
{
  rapidjson::Document request = control_channel_->createEmptyRequestObject(), response;
  request.AddMember("method", "firmware/commitUpdate", request.GetAllocator());
  return control_channel_->executeCommand(request, response);
}

DeviceBase::OperationsBase::OperationsBase(std::unique_ptr<ldcp::control::Session>& control_channel,
  std::unique_ptr<ldcp::data::Session>& data_channel)
  : control_channel_(control_channel)
  , data_channel_(data_channel)
{
}

template<typename T>
std::error_code DeviceBase::PropertiesBase::query(const std::string& entry, T& value)
{
  rapidjson::Document request = control_channel_->createEmptyRequestObject(), response;
  rapidjson::Document::AllocatorType& allocator = request.GetAllocator();

  request.AddMember("method", "device/queryInfo", allocator)
    .AddMember("params", rapidjson::Value().SetObject(), allocator);
  request["params"].AddMember("entry", rapidjson::Value().SetString(entry.c_str(), allocator), allocator);

  std::error_code error_code = control_channel_->executeCommand(request, response);

  if (!error_code)
    response["result"] >> value;

  return error_code;
}

template std::error_code DeviceBase::PropertiesBase::query<int>(const std::string&, int&);
template std::error_code DeviceBase::PropertiesBase::query<bool>(const std::string&, bool&);
template std::error_code DeviceBase::PropertiesBase::query<double>(const std::string&, double&);
template std::error_code DeviceBase::PropertiesBase::query<std::string>(const std::string&, std::string&);

DeviceBase::PropertiesBase::PropertiesBase(std::unique_ptr<ldcp::control::Session>& control_channel)
  : control_channel_(control_channel)
{
}

template<typename T>
std::error_code DeviceBase::SettingsBase::read(const std::string& entry, T& value)
{
  rapidjson::Document request = control_channel_->createEmptyRequestObject(), response;
  rapidjson::Document::AllocatorType& allocator = request.GetAllocator();

  request.AddMember("method", "settings/read", allocator)
    .AddMember("params", rapidjson::Value().SetObject(), allocator);
  request["params"].AddMember("entry", rapidjson::Value().SetString(entry.c_str(), allocator), allocator);

  std::error_code error_code = control_channel_->executeCommand(request, response);

  if (!error_code)
    response["result"] >> value;

  return error_code;
}

template std::error_code DeviceBase::SettingsBase::read<int>(const std::string&, int&);
template std::error_code DeviceBase::SettingsBase::read<bool>(const std::string&, bool&);
template std::error_code DeviceBase::SettingsBase::read<double>(const std::string&, double&);
template std::error_code DeviceBase::SettingsBase::read<std::string>(const std::string&, std::string&);
template std::error_code DeviceBase::SettingsBase::read<std::vector<int>>(const std::string&, std::vector<int>&);

template<typename T>
std::error_code DeviceBase::SettingsBase::readPartial(const std::string& entry, int block_index, T& value)
{
  rapidjson::Document request = control_channel_->createEmptyRequestObject(), response;
  rapidjson::Document::AllocatorType& allocator = request.GetAllocator();

  request.AddMember("method", "settings/read", allocator)
    .AddMember("params", rapidjson::Value().SetObject(), allocator);
  request["params"].AddMember("entry", rapidjson::Value().SetString(entry.c_str(), allocator), allocator)
    .AddMember("block", block_index, allocator);

  std::error_code error_code = control_channel_->executeCommand(request, response);

  if (!error_code)
    response["result"] >> value;

  return error_code;
}

template std::error_code DeviceBase::SettingsBase::readPartial<std::vector<int>>(const std::string&, int, std::vector<int>&);

template<typename T>
std::error_code DeviceBase::SettingsBase::write(const std::string& entry, const T& value)
{
  rapidjson::Document request = control_channel_->createEmptyRequestObject(), response;
  rapidjson::Document::AllocatorType& allocator = request.GetAllocator();

  request.AddMember("method", "settings/write", allocator)
    .AddMember("params", rapidjson::Value().SetObject(), allocator);
  request["params"].AddMember("entry", rapidjson::Value().SetString(entry.c_str(), allocator), allocator)
    .AddMember("value", (ValueWrapper(rapidjson::Value(), allocator) << value), allocator);

  return control_channel_->executeCommand(request, response);
}

template std::error_code DeviceBase::SettingsBase::write<int>(const std::string&, const int&);
template std::error_code DeviceBase::SettingsBase::write<bool>(const std::string&, const bool&);
template std::error_code DeviceBase::SettingsBase::write<double>(const std::string&, const double&);
template std::error_code DeviceBase::SettingsBase::write<std::string>(const std::string&, const std::string&);
template std::error_code DeviceBase::SettingsBase::write<std::vector<int>>(const std::string&, const std::vector<int>&);

template<typename T>
std::error_code DeviceBase::SettingsBase::writePartial(const std::string& entry, int block_index, const T& value)
{
  rapidjson::Document request = control_channel_->createEmptyRequestObject(), response;
  rapidjson::Document::AllocatorType& allocator = request.GetAllocator();

  request.AddMember("method", "settings/write", allocator)
    .AddMember("params", rapidjson::Value().SetObject(), allocator);
  request["params"].AddMember("entry", rapidjson::Value().SetString(entry.c_str(), allocator), allocator)
    .AddMember("block", block_index, allocator)
    .AddMember("value", (ValueWrapper(rapidjson::Value(), allocator) << value), allocator);

  return control_channel_->executeCommand(request, response);
}

template std::error_code DeviceBase::SettingsBase::writePartial<std::vector<int>>(const std::string&, int, const std::vector<int>&);

std::error_code DeviceBase::SettingsBase::persist()
{
  rapidjson::Document request = control_channel_->createEmptyRequestObject(), response;
  request.AddMember("method", "settings/persist", request.GetAllocator());
  return control_channel_->executeCommand(request, response);
}

std::error_code DeviceBase::SettingsBase::persist(const std::string& entry)
{
  rapidjson::Document request = control_channel_->createEmptyRequestObject(), response;
  rapidjson::Document::AllocatorType& allocator = request.GetAllocator();

  request.AddMember("method", "settings/persist", allocator)
    .AddMember("params", rapidjson::Value().SetObject(), allocator);
  request["params"].AddMember("entry", rapidjson::Value().SetString(entry.c_str(), allocator), allocator);

  return control_channel_->executeCommand(request, response);
}

DeviceBase::SettingsBase::SettingsBase(std::unique_ptr<ldcp::control::Session>& control_channel)
  : control_channel_(control_channel)
{
}

}
}
