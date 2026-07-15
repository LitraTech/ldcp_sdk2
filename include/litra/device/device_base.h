#ifndef LITRA_DEVICE_DEVICE_BASE_H_
#define LITRA_DEVICE_DEVICE_BASE_H_

#include <memory>
#include <system_error>

#include "litra/ldcp/address.h"

namespace litra
{

namespace ldcp
{

namespace control
{
class Session;
}

namespace data
{
class Session;
}

}

namespace device
{

class DeviceBase
{
public:
  void setTimeout(int timeout_ms);

  virtual std::error_code open(ldcp::Address address);
  virtual void close();

protected:
  class OperationsBase;
  class PropertiesBase;
  class SettingsBase;

protected:
  DeviceBase();
  virtual ~DeviceBase();

protected:
  std::unique_ptr<ldcp::control::Session> control_channel_;
  std::unique_ptr<ldcp::data::Session> data_channel_;
};

class DeviceBase::OperationsBase
{
public:
  std::error_code beginUpdate();
  std::error_code writeData(const uint8_t data[], int length);
  std::error_code endUpdate();
  std::error_code verifyHash(const uint8_t expected[], bool& passed);
  std::error_code commitUpdate();

protected:
  OperationsBase(std::unique_ptr<ldcp::control::Session>& control_channel,
    std::unique_ptr<ldcp::data::Session>& data_channel);
  virtual ~OperationsBase() = default;

protected:
  std::unique_ptr<ldcp::control::Session>& control_channel_;
  std::unique_ptr<ldcp::data::Session>& data_channel_;
};

class DeviceBase::PropertiesBase
{
public:
  template <typename T>
  std::error_code query(const std::string& entry, T& value);

protected:
  PropertiesBase(std::unique_ptr<ldcp::control::Session>& control_channel);
  virtual ~PropertiesBase() = default;

protected:
  std::unique_ptr<ldcp::control::Session>& control_channel_;
};

class DeviceBase::SettingsBase
{
public:
  template <typename T>
  std::error_code read(const std::string& entry, T& value);
  template <typename T>
  std::error_code readPartial(const std::string& entry, int block_index, T& value);

  template <typename T>
  std::error_code write(const std::string& entry, const T& value);
  template <typename T>
  std::error_code writePartial(const std::string& entry, int block_index, const T& value);

  std::error_code persist();
  std::error_code persist(const std::string& entry);

protected:
  SettingsBase(std::unique_ptr<ldcp::control::Session>& control_channel);
  virtual ~SettingsBase() = default;

protected:
  std::unique_ptr<ldcp::control::Session>& control_channel_;
};

}

}

#endif
