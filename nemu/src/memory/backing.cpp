#include "memory/backing.hpp"

#include <cerrno>
#include <cstring>
#include <new>

namespace nemu::memory {

int ByteBacking::allocate(std::size_t size) noexcept {
  if (size == 0 || data_ != nullptr) return EINVAL;
  data_.reset(new (std::nothrow) std::byte[size]);
  if (data_ == nullptr) return ENOMEM;
  size_ = size;
  clear();
  return 0;
}

void ByteBacking::clear() noexcept {
  if (data_ != nullptr) std::memset(data_.get(), 0, size_);
}

Word ByteBacking::read(std::uint32_t offset, unsigned len) const noexcept {
  Word value = 0;
  // 显式逐字节组合，不依赖宿主端序，也避免未对齐指针解引用。
  for (unsigned i = 0; i < len; ++i) {
    value |= static_cast<Word>(std::to_integer<std::uint8_t>(data_[offset + i]))
             << (8 * i);
  }
  return value;
}

void ByteBacking::write(std::uint32_t offset, unsigned len, Word value) noexcept {
  // 截断转换自然保留当前最低字节，随后右移处理下一个小端字节。
  for (unsigned i = 0; i < len; ++i) {
    data_[offset + i] = static_cast<std::byte>(value >> (8 * i));
  }
}

}  // namespace nemu::memory
