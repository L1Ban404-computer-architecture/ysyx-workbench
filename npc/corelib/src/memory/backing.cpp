#include "memory/backing.hpp"

#include <cerrno>
#include <cstring>
#include <new>

namespace mini_soc::memory {

int ByteBacking::allocate(std::size_t size) noexcept {
  // 禁止重复分配可保持已映射 context 中 data() 地址稳定。
  if (size == 0 || data_ != nullptr)
    return EINVAL;
  data_.reset(new (std::nothrow) std::byte[size]);
  if (data_ == nullptr)
    return ENOMEM;
  size_ = size;
  clear();
  return 0;
}

void ByteBacking::clear() noexcept {
  if (data_ != nullptr)
    std::memset(data_.get(), 0, size_);
}

std::uint32_t ByteBacking::read(std::uint32_t offset,
                                unsigned size) const noexcept {
  std::uint32_t value = 0;
  // 显式拼接字节，不依赖宿主机端序，也避免未对齐的 uint32_t 解引用。
  for (unsigned lane = 0; lane < size; ++lane) {
    value |= static_cast<std::uint32_t>(data_[offset + lane]) << (8 * lane);
  }
  return value;
}

std::uint32_t ByteBacking::readWord(std::uint32_t offset) const noexcept {
  return read(offset, 4);
}

void ByteBacking::writeStrobes(std::uint32_t offset, std::uint32_t data,
                               std::uint8_t strobes) noexcept {
  // CoreBus 的 strobe 位与小端字节通道一一对应：lane 0 是最低地址。
  for (unsigned lane = 0; lane < 4; ++lane) {
    if ((strobes & (1u << lane)) != 0) {
      data_[offset + lane] = static_cast<std::byte>(data >> (8 * lane));
    }
  }
}

} // namespace mini_soc::memory
