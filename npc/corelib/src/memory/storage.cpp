#include "memory/storage.hpp"

#include <cerrno>
#include <climits>
#include <cstring>

#include "config/platform.h"

namespace mini_soc::memory {
namespace {

struct RegionSpec {
  std::uint64_t base;
  std::uint64_t size;
  bool readable;
  bool writable;
  bool executable;
};

// 编译期把 runner 生成契约展开为数据表，使初始化逻辑无需为每类存储重复实现。
constexpr RegionSpec kRegions[] = {
#if CONFIG_HAS_MEMORY_RAM
    {CONFIG_MEMORY_RAM_BASE, CONFIG_MEMORY_RAM_SIZE,
     CONFIG_MEMORY_RAM_READABLE, CONFIG_MEMORY_RAM_WRITABLE,
     CONFIG_MEMORY_RAM_EXECUTABLE},
#endif
#if CONFIG_HAS_MEMORY_SRAM
    {CONFIG_MEMORY_SRAM_BASE, CONFIG_MEMORY_SRAM_SIZE,
     CONFIG_MEMORY_SRAM_READABLE, CONFIG_MEMORY_SRAM_WRITABLE,
     CONFIG_MEMORY_SRAM_EXECUTABLE},
#endif
#if CONFIG_HAS_MEMORY_MROM
    {CONFIG_MEMORY_MROM_BASE, CONFIG_MEMORY_MROM_SIZE,
     CONFIG_MEMORY_MROM_READABLE, CONFIG_MEMORY_MROM_WRITABLE,
     CONFIG_MEMORY_MROM_EXECUTABLE},
#endif
#if CONFIG_HAS_MEMORY_FLASH
    {CONFIG_MEMORY_FLASH_BASE, CONFIG_MEMORY_FLASH_SIZE,
     CONFIG_MEMORY_FLASH_READABLE, CONFIG_MEMORY_FLASH_WRITABLE,
     CONFIG_MEMORY_FLASH_EXECUTABLE},
#endif
#if CONFIG_HAS_MEMORY_PSRAM
    {CONFIG_MEMORY_PSRAM_BASE, CONFIG_MEMORY_PSRAM_SIZE,
     CONFIG_MEMORY_PSRAM_READABLE, CONFIG_MEMORY_PSRAM_WRITABLE,
     CONFIG_MEMORY_PSRAM_EXECUTABLE},
#endif
#if CONFIG_HAS_MEMORY_SDRAM
    {CONFIG_MEMORY_SDRAM_BASE, CONFIG_MEMORY_SDRAM_SIZE,
     CONFIG_MEMORY_SDRAM_READABLE, CONFIG_MEMORY_SDRAM_WRITABLE,
     CONFIG_MEMORY_SDRAM_EXECUTABLE},
#endif
};

static_assert(sizeof(kRegions) / sizeof(kRegions[0]) ==
              config::kMemoryRegionCount);

} // namespace

bus::AccessStatus Storage::read(Memory &memory, std::uint32_t offset,
                                bus::TransferSize size,
                                std::uint32_t *data) noexcept {
  *data = memory.bytes.read(offset, bus::transferBytes(size));
  return bus::AccessStatus::kOk;
}

bus::AccessStatus Storage::write(Memory &memory, std::uint32_t offset,
                                 bus::TransferSize,
                                 std::uint32_t data,
                                 std::uint8_t strobes) noexcept {
  memory.bytes.writeStrobes(offset, data, strobes);
  return bus::AccessStatus::kOk;
}

int Storage::add(AddressSpace &space, std::uint64_t base, std::uint64_t size,
                 bool readable, bool writable, bool executable) noexcept {
  if (count_ == memories_.size() || size == 0 || size > SIZE_MAX)
    return EINVAL;
  Memory &memory = memories_[count_];
  // 先分配再映射，确保 AddressSpace 从不会观察到尚未可用的后备存储。
  int rc = memory.bytes.allocate(static_cast<std::size_t>(size));
  if (rc != 0)
    return rc;
  const unsigned permissions =
      (readable ? static_cast<unsigned>(Permission::kRead) : 0u) |
      (writable ? static_cast<unsigned>(Permission::kWrite) : 0u) |
      (executable ? static_cast<unsigned>(Permission::kExecute) : 0u);
  rc = space.map<Memory, read, write>(base, size, permissions,
                                      bus::RegionKind::kMemory, memory);
  // 只有完整成功后才发布数组元素；后续区域将使用下一个稳定槽位。
  if (rc == 0)
    ++count_;
  return rc;
}

int Storage::initialize(AddressSpace &space) noexcept {
  for (const RegionSpec &region : kRegions) {
    const int rc = add(space, region.base, region.size, region.readable,
                       region.writable, region.executable);
    if (rc != 0)
      return rc;
  }
  // 可执行复位向量是平台能够启动的最低契约要求。
  return space.valid(CONFIG_RESET_VECTOR, 4, Permission::kExecute) ? 0 : EINVAL;
}

void Storage::clear() noexcept {
  for (std::size_t i = 0; i < count_; ++i)
    memories_[i].bytes.clear();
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
      view.kind != bus::RegionKind::kMemory)
    return EFAULT;
  // 所有校验均在 clear() 之前完成，失败的加载不会破坏当前可运行镜像。
  clear();
  if (size != 0) {
    auto &memory = *static_cast<Memory *>(view.context);
    std::memcpy(memory.bytes.data() + CONFIG_IMAGE_LOAD_BASE - view.base, image,
                size);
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
      view.kind != bus::RegionKind::kMemory)
    return EFAULT;
  const auto &memory = *static_cast<const Memory *>(view.context);
  std::memcpy(buffer, memory.bytes.data() + addr - view.base, size);
  return 0;
}

} // namespace mini_soc::memory
