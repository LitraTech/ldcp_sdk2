#ifndef LITRA_LDCP_COMMON_H_
#define LITRA_LDCP_COMMON_H_

#include <system_error>

namespace litra
{
namespace ldcp
{

enum class TransportError
{
};

enum class ProtocolError
{
  kTimedOut = 1,
  kInvalidRequest,
  kInvalidResponse,
  kNotSupported,
  kInvalidParams,
  kDeviceError,
  kUnknownError
};

const std::error_category& TransportCategory() noexcept;

const std::error_category& ProtocolCategory() noexcept;

std::error_code make_error_code(TransportError e);

std::error_code make_error_code(ProtocolError e);

}
}

namespace std
{

template<> struct is_error_code_enum<litra::ldcp::TransportError>
{
  static const bool value = true;
};

template<> struct is_error_code_enum<litra::ldcp::ProtocolError>
{
  static const bool value = true;
};

}

#endif
