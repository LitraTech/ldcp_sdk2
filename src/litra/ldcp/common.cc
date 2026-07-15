#include "litra/ldcp/common.h"

#include <asio.hpp>

namespace litra
{
namespace ldcp
{

class TransportErrorCategory : public std::error_category
{
public:
  const char* name() const noexcept
  {
    return "ldcp.transport";
  }

  std::string message(int value) const
  {
    asio::error::basic_errors asio_error = static_cast<asio::error::basic_errors>(value);
    return asio::error::make_error_code(asio_error).message();
  }
};

class ProtocolErrorCategory : public std::error_category
{
public:
  const char* name() const noexcept
  {
    return "ldcp.protocol";
  }

  std::string message(int value) const
  {
    switch (value) {
      case static_cast<int>(ProtocolError::kTimedOut):
        return "Timed out";
      case static_cast<int>(ProtocolError::kInvalidRequest):
        return "Invalid request";
      case static_cast<int>(ProtocolError::kInvalidResponse):
        return "Invalid response";
      case static_cast<int>(ProtocolError::kNotSupported):
        return "Not supported";
      case static_cast<int>(ProtocolError::kInvalidParams):
        return "Invalid parameters";
      case static_cast<int>(ProtocolError::kDeviceError):
        return "Device error";
      default:
        return "Unknown error";
    }
  }
};

const std::error_category& TransportCategory() noexcept
{
  static TransportErrorCategory instance;
  return instance;
}

const std::error_category& ProtocolCategory() noexcept
{
  static ProtocolErrorCategory instance;
  return instance;
}

std::error_code make_error_code(TransportError e)
{
  return std::error_code(static_cast<int>(e), TransportCategory());
}

std::error_code make_error_code(ProtocolError e)
{
  return std::error_code(static_cast<int>(e), ProtocolCategory());
}

}
}
