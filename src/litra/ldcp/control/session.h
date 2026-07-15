#ifndef LITRA_LDCP_CONTROL_SESSION_H_
#define LITRA_LDCP_CONTROL_SESSION_H_

#include "litra/ldcp/address.h"
#include "litra/ldcp/control/transport.h"

#include "rapidjson/document.h"

namespace litra
{
namespace ldcp
{
namespace control
{

class Session
{
public:
  Session();

  void setTimeout(int timeout_ms);
  std::error_code open(Address remote_address);
  void close();

  rapidjson::Document createEmptyRequestObject();
  std::error_code executeCommand(rapidjson::Document& request,
    rapidjson::Document& response);
  void executeCommand(rapidjson::Document& request);

private:
  void handleRxMessage(const std::string& message);
  void handleError(std::error_code error_code);

  rapidjson::Document parseRxMessage(const std::string& message);
  std::string encapsulateTxMessage(const rapidjson::Document& request);

private:
  static const int kDefaultTimeoutMs = 3000;

private:
  std::unique_ptr<Transport> transport_;

  int timeout_ms_;

  int command_id_;
  std::mutex command_mutex_;

  std::unique_ptr<rapidjson::Document> response_;
  std::mutex response_mutex_;
  std::condition_variable response_cv_;

  std::error_code error_;
};

}
}
}

#endif
