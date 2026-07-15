#include "litra/device/c1/data_types.h"

namespace litra
{
namespace device
{
namespace c1
{

PointCloudPacket::PointCloudPacket()
  : payload_(new Payload(data_))
{
}

PointCloudPacket::PointCloudPacket(std::vector<uint8_t>&& data)
  : PointCloudPacket()
{
  data_ = data;
}

PointCloudPacket::PointCloudPacket(PointCloudPacket&& other)
  : PointCloudPacket()
{
  data_ = std::move(other.data_);
}

PointCloudPacket& PointCloudPacket::operator=(PointCloudPacket&& other)
{
  if (this != &other)
    data_ = std::move(other.data_);
  return *this;
}

const PointCloudPacket::Header* PointCloudPacket::header()
{
  return reinterpret_cast<const PointCloudPacket::Header*>(data_.data());
}

const PointCloudPacket::Payload* PointCloudPacket::payload()
{
  return payload_.get();
}

PointCloudPacket::Payload::Payload(const std::vector<uint8_t>& data)
  : data_(data)
{
}

const uint32_t* PointCloudPacket::Payload::radialDistances() const
{
  return reinterpret_cast<const uint32_t*>(data_.data() + sizeof(Header));
}

const int32_t* PointCloudPacket::Payload::elevationAngles() const
{
  const Header* header = reinterpret_cast<const Header*>(data_.data());
  return reinterpret_cast<const int32_t*>(
    data_.data() + sizeof(Header) + header->block_length * sizeof(int)
  );
}

const int32_t* PointCloudPacket::Payload::azimuthalAngles() const
{
  const Header* header = reinterpret_cast<const Header*>(data_.data());
  return reinterpret_cast<const int32_t*>(
    data_.data() + sizeof(Header) + 2 * header->block_length * sizeof(int)
  );
}

const uint16_t* PointCloudPacket::Payload::intensities() const
{
  const Header* header = reinterpret_cast<const Header*>(data_.data());
  return reinterpret_cast<const uint16_t*>(
    data_.data() + sizeof(Header) + 3 * header->block_length * sizeof(int)
  );
}

}
}
}
