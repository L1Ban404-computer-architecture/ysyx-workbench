#pragma once

#include <cstddef>
#include <cstdint>

#include "memory/address_space.hpp"
#include "memory/backing.hpp"

namespace mini_soc::memory {

// 持有 NPC 平台唯一的 RAM。AddressSpace 借用 RAM 后备对象直至模型销毁。
class Storage {
public:
  /// 分配并映射 RAM，同时验证复位向量可取指。
  int initialize(AddressSpace &space) noexcept;
  /// 清零 RAM 后，将裸镜像复制到 CONFIG_IMAGE_LOAD_BASE。
  int loadImage(AddressSpace &space, const void *image,
                std::size_t size) noexcept;
  /// 无副作用地读取普通存储；拒绝 MMIO 和跨区域读取。
  int debugRead(const AddressSpace &space, std::uint64_t addr, void *buffer,
                std::size_t size) const noexcept;

private:
  static bus::AccessStatus read(ByteBacking &, std::uint32_t, bus::TransferSize,
                                std::uint32_t *) noexcept;
  static bus::AccessStatus write(ByteBacking &, std::uint32_t, bus::TransferSize,
                                 std::uint32_t, std::uint8_t) noexcept;

  ByteBacking ram_;
};

} // namespace mini_soc::memory
