#include "litra/device/device_notifier.h"

#ifdef __linux__

#include "avahi-client/client.h"
#include "avahi-client/lookup.h"
#include "avahi-common/simple-watch.h"

#include <thread>

#include <arpa/inet.h>

namespace litra
{
namespace device
{

class DeviceNotifierImpl : public DeviceNotifier
{
public:
  DeviceNotifierImpl();

  bool start() override;
  void stop() override;

private:
  static void clientCallback(AvahiClient* s, AvahiClientState state, void* userdata);
  static void serviceBrowserCallback(AvahiServiceBrowser* b,
    AvahiIfIndex interface, AvahiProtocol protocol, AvahiBrowserEvent event,
    const char* name, const char* type, const char* domain,
    AvahiLookupResultFlags flags, void* userdata);
  static void serviceResolverCallback(AvahiServiceResolver* r,
    AvahiIfIndex interface, AvahiProtocol protocol, AvahiResolverEvent event,
    const char* name, const char* type, const char* domain,
    const char* host_name, const AvahiAddress* a, uint16_t port,
    AvahiStringList* txt, AvahiLookupResultFlags flags, void* userdata);

private:
  std::thread thread_;
  AvahiClient* client_;
  AvahiServiceBrowser* service_browser_;
  AvahiSimplePoll* simple_poll_;
};

DeviceNotifierImpl::DeviceNotifierImpl()
  : client_(nullptr)
  , service_browser_(nullptr)
  , simple_poll_(nullptr)
{
}

bool DeviceNotifierImpl::start()
{
  simple_poll_ = avahi_simple_poll_new();
  if (!simple_poll_)
    goto FAIL_CLEAN_UP;
  client_ = avahi_client_new(avahi_simple_poll_get(simple_poll_), {},
    clientCallback, nullptr, nullptr);
  if (!client_)
    goto FAIL_CLEAN_UP;
  service_browser_ = avahi_service_browser_new(client_, AVAHI_IF_UNSPEC,
    AVAHI_PROTO_INET, "_ldcp._tcp", nullptr, {}, serviceBrowserCallback, this);
  if (!service_browser_)
    goto FAIL_CLEAN_UP;
  thread_ = std::thread([&]() { avahi_simple_poll_loop(simple_poll_); });
  return true;

FAIL_CLEAN_UP:
  if (service_browser_)
    avahi_service_browser_free(service_browser_);
  if (client_)
    avahi_client_free(client_);
  if (simple_poll_)
    avahi_simple_poll_free(simple_poll_);
  return false;
}

void DeviceNotifierImpl::stop()
{
  avahi_simple_poll_quit(simple_poll_);
  thread_.join();
}

void DeviceNotifierImpl::clientCallback(
  AvahiClient* s, AvahiClientState state, void* userdata)
{
}

void DeviceNotifierImpl::serviceBrowserCallback(AvahiServiceBrowser* b,
  AvahiIfIndex interface, AvahiProtocol protocol, AvahiBrowserEvent event,
  const char* name, const char* type, const char* domain,
  AvahiLookupResultFlags flags, void* userdata)
{
  DeviceNotifierImpl* notifier = (DeviceNotifierImpl*)userdata;

  switch (event) {
    case AVAHI_BROWSER_NEW:
      avahi_service_resolver_new(notifier->client_, interface, protocol, name,
        type, domain, AVAHI_PROTO_INET, {}, serviceResolverCallback, notifier);
      break;
    case AVAHI_BROWSER_REMOVE:
      if (notifier->device_offline_callback_)
        notifier->device_offline_callback_(name);
      break;
    default:
      break;
  }
}

void DeviceNotifierImpl::serviceResolverCallback(AvahiServiceResolver* r,
  AvahiIfIndex interface, AvahiProtocol protocol, AvahiResolverEvent event,
  const char* name, const char* type, const char* domain, const char* host_name,
  const AvahiAddress* a, uint16_t port, AvahiStringList* txt,
  AvahiLookupResultFlags flags, void* userdata)
{
  DeviceNotifierImpl* notifier = (DeviceNotifierImpl*)userdata;

  switch (event) {
    case AVAHI_RESOLVER_FOUND: {
      DeviceInfo device_info = {
        name,
        ldcp::Address(
          inet_ntoa(*(struct in_addr*)&(a->data.ipv4.address)),
          port
        )
      };
      while (txt) {
        std::string key_value_pair = (char*)avahi_string_list_get_text(txt);
        size_t position = key_value_pair.find('=');
        if (position != std::string::npos) {
          int length = avahi_string_list_get_size(txt);
          std::string key = key_value_pair.substr(0, position);
          std::string value = key_value_pair.substr(position + 1, length - position);
          device_info.metadata[key] = value;
        }
        txt = avahi_string_list_get_next(txt);
      }
      if (notifier->device_online_callback_)
        notifier->device_online_callback_(device_info);
      break;
    }
    default:
      break;
  }
  avahi_service_resolver_free(r);
}

}
}

#elif _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef _WINSOCK_DEPRECATED_NO_WARNINGS
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#endif

#include "dns_sd.h"

#include <array>
#include <thread>

#include <WinSock2.h>

namespace litra
{
namespace device
{

struct mDNSRecord
{
  std::string service_name;
  std::string host_name;
  int port;
  std::string txt_record;
};

class DeviceNotifierImpl : public DeviceNotifier
{
public:
  DeviceNotifierImpl();

  bool start() override;
  void stop() override;

private:
  static void DNSSD_API serviceBrowseCallback(DNSServiceRef sdRef,
    DNSServiceFlags flags, uint32_t interfaceIndex,
    DNSServiceErrorType errorCode, const char* serviceName, const char* regtype,
    const char* replyDomain, void* context);
  static void DNSSD_API serviceResolveCallback(DNSServiceRef sdRef,
    DNSServiceFlags flags, uint32_t interfaceIndex,
    DNSServiceErrorType errorCode, const char* fullname, const char* hosttarget,
    uint16_t port, uint16_t txtLen, const unsigned char* txtRecord,
    void* context);
  static void DNSSD_API serviceGetAddrInfoCallback(DNSServiceRef sdRef,
    DNSServiceFlags flags, uint32_t interfaceIndex,
    DNSServiceErrorType errorCode, const char* hostname,
    const struct sockaddr* address, uint32_t ttl, void* context);

private:
  std::thread thread_;
  bool active_flag_;
  std::list<DNSServiceRef> pending_requests_;
  FD_SET read_set_;
  std::list<mDNSRecord> mdns_records_;
};

DeviceNotifierImpl::DeviceNotifierImpl()
  : active_flag_(false)
{
}

bool DeviceNotifierImpl::start()
{
  DNSServiceRef request = nullptr;
  DNSServiceErrorType error = DNSServiceBrowse(
    &request, 0, 0, "_ldcp._tcp", "", serviceBrowseCallback, this);
  if (error != 0)
    return false;
  else {
    pending_requests_.clear();
    pending_requests_.push_front(request);
    FD_ZERO(&read_set_);
    FD_SET(DNSServiceRefSockFD(request), &read_set_);

    thread_ = std::thread([&]() {
      active_flag_ = true;
      while (active_flag_) {
        FD_SET read_set_copy = read_set_;
        struct timeval timeout = { 0, 1000 };
        int result = select(0, &read_set_copy, nullptr, nullptr, &timeout);
        if (result > 0) {
          std::list<DNSServiceRef>::iterator iter = pending_requests_.begin();
          while (iter != pending_requests_.end()) {
            DNSServiceRef current_request = *iter++;
            if (FD_ISSET(DNSServiceRefSockFD(current_request), &read_set_copy))
              DNSServiceProcessResult(current_request);
          }
        }
      }
    });

    return true;
  }
}

void DeviceNotifierImpl::stop()
{
  if (active_flag_) {
    active_flag_ = false;
    thread_.join();
  }
}

void DeviceNotifierImpl::serviceBrowseCallback(DNSServiceRef sdRef,
  DNSServiceFlags flags, uint32_t interfaceIndex, DNSServiceErrorType errorCode,
  const char* serviceName, const char* regtype, const char* replyDomain,
  void* context)
{
  DeviceNotifierImpl* notifier = (DeviceNotifierImpl*)context;

  std::string id = serviceName;
  if (flags & kDNSServiceFlagsAdd) {
    DNSServiceRef request = nullptr;
    DNSServiceErrorType error = DNSServiceResolve(&request, 0, interfaceIndex,
      serviceName, regtype, replyDomain, serviceResolveCallback, context);
    if (error == 0) {
      notifier->pending_requests_.push_front(request);
      FD_SET(DNSServiceRefSockFD(request), &notifier->read_set_);
    }
  }
  else {
    if (notifier->device_offline_callback_)
      notifier->device_offline_callback_(id);
  }
}

void DeviceNotifierImpl::serviceResolveCallback(DNSServiceRef sdRef,
  DNSServiceFlags flags, uint32_t interfaceIndex, DNSServiceErrorType errorCode,
  const char* fullname, const char* hosttarget, uint16_t port, uint16_t txtLen,
  const unsigned char* txtRecord, void* context)
{
  DeviceNotifierImpl* notifier = (DeviceNotifierImpl*)context;

  DNSServiceRef request = nullptr;
  DNSServiceErrorType result = DNSServiceGetAddrInfo(&request,
    kDNSServiceFlagsTimeout, interfaceIndex, kDNSServiceProtocol_IPv4,
    hosttarget, serviceGetAddrInfoCallback, context);
  if (result == 0) {
    std::string id(fullname, strchr(fullname, '.') - fullname);
    notifier->mdns_records_.push_back(
      { id, hosttarget, port, std::string((const char*)txtRecord, txtLen) }
    );
    notifier->pending_requests_.push_front(request);
    FD_SET(DNSServiceRefSockFD(request), &notifier->read_set_);
  }

  if (!(flags & kDNSServiceFlagsMoreComing)) {
    notifier->pending_requests_.remove(sdRef);
    FD_CLR(DNSServiceRefSockFD(sdRef), &notifier->read_set_);
  }
}

void DeviceNotifierImpl::serviceGetAddrInfoCallback(DNSServiceRef sdRef,
  DNSServiceFlags flags, uint32_t interfaceIndex, DNSServiceErrorType errorCode,
  const char* hostname, const sockaddr* address, uint32_t ttl, void* context)
{
  DeviceNotifierImpl* notifier = (DeviceNotifierImpl*)context;

  auto iter = std::find_if(
    notifier->mdns_records_.begin(),
    notifier->mdns_records_.end(),
    [hostname](const mDNSRecord& record) {
      return (record.host_name == hostname);
    }
  );
  if (iter != notifier->mdns_records_.end()) {
    DeviceInfo new_entry = {
      iter->service_name,
      ldcp::Address(
        inet_ntoa(((struct sockaddr_in*)address)->sin_addr),
        ntohs(iter->port)
      )
    };
    int count = TXTRecordGetCount((uint16_t)iter->txt_record.length(), iter->txt_record.c_str());
    for (int i = 0; i < count; i++) {
      std::array<char, 256> key_buf;
      uint8_t value_len = 0, *value_ptr = nullptr;
      if (TXTRecordGetItemAtIndex((uint16_t)iter->txt_record.length(),
            iter->txt_record.c_str(), i, (uint16_t)key_buf.size(),
            key_buf.data(), &value_len, (const void**)&value_ptr
          ) == kDNSServiceErr_NoError) {
        if (value_len > 0)
          new_entry.metadata[key_buf.data()] = std::string((char*)value_ptr, value_len);
      }
    }
    notifier->mdns_records_.erase(iter);
    if (notifier->device_online_callback_)
      notifier->device_online_callback_(new_entry);
  }

  if (!(flags & kDNSServiceFlagsMoreComing)) {
    notifier->pending_requests_.remove(sdRef);
    FD_CLR(DNSServiceRefSockFD(sdRef), &notifier->read_set_);
  }
}

}
}

#endif

namespace litra
{
namespace device
{

DeviceNotifier* DeviceNotifier::instance()
{
  static DeviceNotifierImpl instance;
  return &instance;
}

void DeviceNotifier::setDeviceOnlineCallback(DeviceOnlineCallback callback)
{
  device_online_callback_ = callback;
}

void DeviceNotifier::setDeviceOfflineCallback(DeviceOfflineCallback callback)
{
  device_offline_callback_ = callback;
}

}
}
