#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>

namespace mini_soc::memory {

/// 连续、零初始化的字节后备存储。
///
/// 本类只负责存储与小端字节通道，不做边界检查；调用方必须先通过 AddressSpace
/// 验证完整事务位于区域内。对象不可复制，内存由 unique_ptr 独占。
class ByteBacking {
public:
  /// 分配且清零 size 字节。每个实例只允许成功分配一次，返回 errno 风格错误码。
  int allocate(std::size_t size) noexcept;
  /// 将已分配区域全部清零；未分配时为空操作。
  void clear() noexcept;
  /// 按 RISC-V 小端序读取 offset 起始的 size 个字节并右对齐。
  std::uint32_t read(std::uint32_t offset, unsigned size) const noexcept;
  /// 按 RISC-V 小端序读取 offset 起始的 32 位字。
  std::uint32_t readWord(std::uint32_t offset) const noexcept;
  /// 按 strobes 指定的字节通道写入 32 位数据，未选中的字节保持不变。
  void writeStrobes(std::uint32_t offset, std::uint32_t data,
                    std::uint8_t strobes) noexcept;

  std::byte *data() noexcept { return data_.get(); }
  const std::byte *data() const noexcept { return data_.get(); }
  std::size_t size() const noexcept { return size_; }

private:
  std::unique_ptr<std::byte[]> data_;
  std::size_t size_ = 0;
};

} // namespace mini_soc::memory
