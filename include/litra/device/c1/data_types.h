#ifndef LITRA_DEVICE_C1_DATA_TYPES_H_
#define LITRA_DEVICE_C1_DATA_TYPES_H_

#include <memory>
#include <vector>

namespace litra
{
namespace device
{
namespace c1
{

struct PointCloudPacket
{
public:
  struct Header;
  struct Payload;

public:
  PointCloudPacket();
  PointCloudPacket(std::vector<uint8_t>&& data);
  PointCloudPacket(PointCloudPacket&& other);

  PointCloudPacket& operator=(PointCloudPacket&& other);

  const Header* header();
  const Payload* payload();

private:
  std::vector<uint8_t> data_;

  std::unique_ptr<Payload> payload_;
};

#pragma pack(push, 1)
struct PointCloudPacket::Header
{
  char version[4];
  uint16_t udp_index;
  uint16_t frame_index;
  uint16_t block_index;
  uint16_t block_count;
  uint16_t reserved;
  uint16_t block_length;
  uint64_t timestamp;
  uint16_t checksum;
  uint16_t flags;
};
#pragma pack(pop)

struct PointCloudPacket::Payload
{
public:
  Payload(const std::vector<uint8_t>& data);

  const uint32_t* radialDistances() const;
  const int32_t* elevationAngles() const;
  const int32_t* azimuthalAngles() const;
  const uint16_t* intensities() const;

private:
  const std::vector<uint8_t>& data_;
};

struct ImuPacket
{
public:
  struct Header;
  struct Payload;

public:
  ImuPacket();
  ImuPacket(std::vector<uint8_t>&& data);
  ImuPacket(ImuPacket&& other);

  ImuPacket& operator=(ImuPacket&& other);

  const Header* header();
  const Payload* payload();

private:
  std::vector<uint8_t> data_;

  std::unique_ptr<Payload> payload_;
};

#pragma pack(push, 1)
struct ImuPacket::Header
{
  char version[4];
  uint16_t reserved;
  uint16_t checksum;
};
#pragma pack(pop)

struct ImuPacket::Payload
{
public:
  Payload(const std::vector<uint8_t>& data);

  const float* accelerationData() const;
  const float* gyroscopeData() const;
  uint64_t timestamp() const;

private:
  const std::vector<uint8_t>& data_;
};

enum class BootMode
{
  kNormal, kMaintenance
};

}
}
}

#endif
