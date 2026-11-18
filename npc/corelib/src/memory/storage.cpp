#include "memory/storage.hpp"

#include <cerrno>
#include <cstring>

#include "config/platform.h"

namespace mini_soc::memory {

bus::AccessStatus Storage::read(ByteBacking &ram, std::uint32_t offset,
                                bus::TransferSize size,
                                std::uint32_t *data) noexcept {
  *data = ram.read(offset, bus::transferBytes(size));
  return bus::AccessStatus::kOk;
}

bus::AccessStatus Storage::write(ByteBacking &ram, std::uint32_t offset,
                                 bus::TransferSize, std::uint32_t data,
                                 std::uint8_t strobes) noexcept {
  ram.writeStrobes(offset, data, strobes);
  return bus::AccessStatus::kOk;
}

int Storage::initialize(AddressSpace &space) noexcept {
  // 独立 NPC 只有一个读、写、执行共用的 RAM 窗口。
  static_assert(config::kMemoryRegionCount == 1);
  static_assert(CONFIG_HAS_MEMORY_RAM && CONFIG_MEMORY_RAM_READABLE &&
                CONFIG_MEMORY_RAM_WRITABLE && CONFIG_MEMORY_RAM_EXECUTABLE);
  static_assert(CONFIG_MEMORY_RAM_SIZE > 0 && CONFIG_MEMORY_RAM_SIZE <= SIZE_MAX);
  int rc = ram_.allocate(CONFIG_MEMORY_RAM_SIZE);
  if (rc != 0) return rc;

  constexpr unsigned permissions = Permission::kRead | Permission::kWrite |
                                   static_cast<unsigned>(Permission::kExecute);
  rc = space.map<ByteBacking, read, write>(CONFIG_MEMORY_RAM_BASE,
      CONFIG_MEMORY_RAM_SIZE, permissions, bus::RegionKind::kMemory, ram_);
  if (rc != 0) return rc;
  return space.valid(CONFIG_RESET_VECTOR, 4, Permission::kExecute) ? 0 : EINVAL;
}

int Storage::loadImage(AddressSpace &space, const void *image,
                       std::size_t size) noexcept {
  if (size > CONFIG_IMAGE_MAX_SIZE)
    return EFBIG;
  if (image == nullptr && size != 0)
    return EINVAL;
  AddressSpace::RegionView view;
  // 即便空镜像也验证加载基址有效；size=0 不能传给 resolveRange()。
  if (space.resolveRange(CONFIG_IMAGE_LOAD_BASE, size == 0 ? 1 : size, &view) !=
          bus::AccessStatus::kOk ||
      view.context != &ram_)
    return EFAULT;
  // 校验通过后再清零 RAM，保留加载失败前的镜像。
  ram_.clear();
  if (size != 0) {
    std::memcpy(ram_.data() + (CONFIG_IMAGE_LOAD_BASE - view.base), image, size);
  }
  return 0;
}

int Storage::debugRead(const AddressSpace &space, std::uint64_t addr,
                       void *buffer, std::size_t size) const noexcept {
  if (buffer == nullptr && size != 0)
    return EINVAL;
  if (size == 0)
    return 0;
  AddressSpace::RegionView view;
  // 调试接口直接复制后备字节，绝不调用 MMIO read 回调，因而不会消费设备状态。
  if (space.resolveRange(addr, size, &view) != bus::AccessStatus::kOk ||
      view.context != &ram_)
    return EFAULT;
  std::memcpy(buffer, ram_.data() + (addr - view.base), size);
  return 0;
}

} // namespace mini_soc::memory
