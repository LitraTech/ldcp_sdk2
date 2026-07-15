#ifndef LITRA_LDCP_LOCATION_H_
#define LITRA_LDCP_LOCATION_H_

#include <string>

namespace litra
{
namespace ldcp
{

class Address
{
public:
  Address(std::string ip, int port)
    : ip_(ip), port_(port)
  {
  }

  const std::string& ip() const
  {
    return ip_;
  }

  int port() const
  {
    return port_;
  }

private:
  std::string ip_;
  int port_;
};

}
}

#endif
