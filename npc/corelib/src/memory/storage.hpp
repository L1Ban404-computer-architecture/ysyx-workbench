#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "config/contract.hpp"
#include "memory/address_space.hpp"
#include "memory/backing.hpp"

namespace mini_soc::memory {

/// runner 契约中全部普通存储区域的拥有者。
///
/// initialize() 按契约创建后备内存并映射到 AddressSpace；对象地址随后不得移动，
/// 因为 AddressSpace 保存了各 Memory 元素的无所有权指针。
class Storage {
public:
  /// 分配并映射契约启用的所有存储区，同时验证复位向量可取指。
  int initialize(AddressSpace &space) noexcept;
  /// 清零所有存储区域，不改变地址映射。
  void clear() noexcept;
  /// 清零平台存储后，将裸镜像复制到 CONFIG_IMAGE_LOAD_BASE。
  int loadImage(AddressSpace &space, const void *image,
                std::size_t size) noexcept;
  /// 无副作用地读取普通存储；拒绝 MMIO 和跨区域读取。
  int debugRead(const AddressSpace &space, std::uint64_t addr, void *buffer,
                std::size_t size) const noexcept;

private:
  struct Memory {
    ByteBacking bytes;
  };
  static bus::AccessStatus read(Memory &, std::uint32_t, bus::TransferSize,
                                std::uint32_t *) noexcept;
  static bus::AccessStatus write(Memory &, std::uint32_t, bus::TransferSize,
                                 std::uint32_t, std::uint8_t) noexcept;
  int add(AddressSpace &, std::uint64_t, std::uint64_t, bool, bool,
          bool) noexcept;

  std::array<Memory,
             config::kMemoryRegionCount == 0 ? 1 : config::kMemoryRegionCount>
      memories_{};
  std::size_t count_ = 0;
};

} // namespace mini_soc::memory
