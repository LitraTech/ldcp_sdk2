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

ImuPacket::ImuPacket()
  : payload_(new Payload(data_))
{
}

ImuPacket::ImuPacket(std::vector<uint8_t>&& data)
  : ImuPacket()
{
  data_ = std::move(data);
}

ImuPacket::ImuPacket(ImuPacket&& other)
  : ImuPacket()
{
  data_ = std::move(other.data_);
}

ImuPacket& ImuPacket::operator=(ImuPacket&& other)
{
  if (this != &other)
    data_ = std::move(other.data_);
  return *this;
}

const ImuPacket::Header* ImuPacket::header()
{
  return reinterpret_cast<const ImuPacket::Header*>(data_.data());
}

const ImuPacket::Payload* ImuPacket::payload()
{
  return payload_.get();
}

ImuPacket::Payload::Payload(const std::vector<uint8_t>& data)
  : data_(data)
{
}

const float* ImuPacket::Payload::accelerationData() const
{
  return reinterpret_cast<const float*>(data_.data() + sizeof(Header));
}

const float* ImuPacket::Payload::gyroscopeData() const
{
  return reinterpret_cast<const float*>(
    data_.data() + sizeof(Header) + 3 * sizeof(float)
  );
}

uint64_t ImuPacket::Payload::timestamp() const
{
  return *reinterpret_cast<const uint64_t*>(
    data_.data() + sizeof(Header) + 6 * sizeof(float)
  );
}

}
}
}
