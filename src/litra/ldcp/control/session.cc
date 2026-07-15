#include "litra/ldcp/common.h"
#include "litra/ldcp/control/session.h"

#include <functional>

#include "rapidjson/stringbuffer.h"
#include "rapidjson/writer.h"

namespace litra
{
namespace ldcp
{
namespace control
{

enum class JsonrpcError
{
  kParseError = -32700,
  kInvalidRequest = -32600,
  kMethodNotFound = -32601,
  kInvalidParams = -32602,
  kInternalError = -32603
};

Session::Session()
  : timeout_ms_(kDefaultTimeoutMs)
  , command_id_(-1)
{
}

void Session::setTimeout(int timeout_ms)
{
  timeout_ms_ = timeout_ms;
}

std::error_code Session::open(Address remote_address)
{
  std::error_code error_code;

  transport_ = std::unique_ptr<Transport>(new Transport);
  transport_->setRxMessageCallback(
    std::bind(&Session::handleRxMessage, this, std::placeholders::_1)
  );
  transport_->setErrorCallback(
    std::bind(&Session::handleError, this, std::placeholders::_1)
  );
  error_code = transport_->open(remote_address, timeout_ms_);

  if (error_code)
    transport_ = nullptr;

  return error_code;
}

void Session::close()
{
  if (transport_) {
    transport_->close();
    transport_ = nullptr;
  }
  timeout_ms_ = kDefaultTimeoutMs;
  command_id_ = -1;
  response_ = nullptr;
  error_ = {};
}

rapidjson::Document Session::createEmptyRequestObject()
{
  rapidjson::Document request(rapidjson::kObjectType);
  request.AddMember("jsonrpc", "2.0", request.GetAllocator());
  return request;
}

std::error_code Session::executeCommand(rapidjson::Document& request, rapidjson::Document& response)
{
  std::lock_guard<std::mutex> command_lock(command_mutex_);
  std::unique_lock<std::mutex> response_lock(response_mutex_);

  if (error_) {
    const std::error_category& recoverable_error_category = ProtocolCategory();
    if (error_.category() == recoverable_error_category)
      error_ = {};
  }

  request.AddMember("id", ++command_id_, request.GetAllocator());
  transport_->transmitMessage(encapsulateTxMessage(request));

  bool error_occurred = false, response_available = false;
  bool wait_result = response_cv_.wait_until(
    response_lock,
    timeout_ms_ >= 0 ?
      std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms_) :
      std::chrono::steady_clock::time_point::max(),
    [&]() {
      error_occurred = static_cast<bool>(error_);
      response_available = (response_ && (*response_)["id"] == command_id_);
      return (error_occurred || response_available);
    }
  );

  if (wait_result) {
    if (error_occurred)
      return error_;
    else {
      if (response_->HasMember("result")) {
        response = std::move(*response_);
        response_ = nullptr;
        return {};
      }
      else {
        if ((*response_)["error"].IsObject() &&
            (*response_)["error"].HasMember("code") &&
            (*response_)["error"]["code"].IsInt()) {
          JsonrpcError jsonrpc_error = static_cast<JsonrpcError>(
            (*response_)["error"]["code"].GetInt()
          );
          switch (jsonrpc_error) {
            case JsonrpcError::kParseError:
            case JsonrpcError::kInvalidRequest:
              return ProtocolError::kInvalidRequest;
            case JsonrpcError::kMethodNotFound:
              return ProtocolError::kNotSupported;
            case JsonrpcError::kInvalidParams:
              return ProtocolError::kInvalidParams;
            case JsonrpcError::kInternalError:
              return ProtocolError::kDeviceError;
            default:
              return ProtocolError::kUnknownError;
          }
        }
        else
          return ProtocolError::kInvalidResponse;
      }
    }
  }
  else
    return ProtocolError::kTimedOut;
}

void Session::executeCommand(rapidjson::Document& request)
{
  std::lock_guard<std::mutex> command_lock(command_mutex_);
  request.AddMember("id", ++command_id_, request.GetAllocator());
  transport_->transmitMessage(encapsulateTxMessage(request));
}

void Session::handleRxMessage(const std::string& message)
{
  try {
    rapidjson::Document document = parseRxMessage(message);
    if (document.HasMember("id")) {
      std::lock_guard<std::mutex> response_lock(response_mutex_);
      if (document["id"] == command_id_) {
        response_.reset(new rapidjson::Document(std::move(document)));
        response_cv_.notify_one();
      }
    }
  }
  catch (const std::system_error& system_error) {
    handleError(system_error.code());
  }
}

void Session::handleError(std::error_code error_code)
{
  std::lock_guard<std::mutex> response_lock(response_mutex_);
  error_ = error_code;
  response_cv_.notify_all();
}

rapidjson::Document Session::parseRxMessage(const std::string& message)
{
  rapidjson::Document document;

  document.Parse(message.c_str());
  if (document.HasParseError())
    throw std::system_error(ProtocolError::kInvalidResponse);
  else {
    if (!(document.HasMember("jsonrpc") && document["jsonrpc"] == "2.0"))
      throw std::system_error(ProtocolError::kInvalidResponse);
    if (document.HasMember("id")) {
      if (!((document.HasMember("result") && !document.HasMember("error")) ||
            (!document.HasMember("result") && document.HasMember("error"))))
        throw std::system_error(ProtocolError::kInvalidResponse);
    }
    else {
      if (document.HasMember("result") || document.HasMember("error"))
        throw std::system_error(ProtocolError::kInvalidResponse);
    }
  }

  return document;
}

std::string Session::encapsulateTxMessage(const rapidjson::Document& request)
{
  rapidjson::StringBuffer string_buffer;
  rapidjson::Writer<rapidjson::StringBuffer> writer(string_buffer);
  request.Accept(writer);
  return std::string(string_buffer.GetString()) + "\r\n";
}

}
}
}
