#pragma once

#include <cstddef>
#include <memory>

#include "core/types.hpp"

namespace nemu::memory {

/// 一段拥有所有权的零初始化字节存储。
///
/// 分配只发生在模型初始化阶段；read/write 假定调用者已通过 AddressSpace 完成边界
/// 检查，以保持热路径紧凑。多字节访问固定采用 RISC-V 小端顺序。
class ByteBacking {
 public:
  /// 使用 nothrow new[] 分配且清零；重复分配或零长度返回 EINVAL。
  int allocate(std::size_t size) noexcept;
  /// 将已分配区域全部清零；未分配时为空操作。
  void clear() noexcept;
  /// 从有效范围读取 1/2/4 字节并按小端组合为 Word。
  Word read(std::uint32_t offset, unsigned len) const noexcept;
  /// 将 Word 的低 len 字节按小端顺序写入有效范围。
  void write(std::uint32_t offset, unsigned len, Word value) noexcept;

  std::byte *data() noexcept { return data_.get(); }
  const std::byte *data() const noexcept { return data_.get(); }
  std::size_t size() const noexcept { return size_; }

 private:
  std::unique_ptr<std::byte[]> data_;
  std::size_t size_ = 0;
};

}  // namespace nemu::memory
