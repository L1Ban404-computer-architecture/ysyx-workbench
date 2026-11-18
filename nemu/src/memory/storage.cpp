#include "memory/storage.hpp"

#include <cerrno>
#include <cstring>

namespace nemu::memory {
namespace {

constexpr bool validWidth(unsigned len) noexcept {
  return len == 1 || len == 2 || len == 4;
}

constexpr bool hasPermission(unsigned permissions, Permission permission) noexcept {
  return (permissions & static_cast<unsigned>(permission)) != 0;
}

}  // namespace

AccessStatus Storage::readMemory(Memory &memory, std::uint32_t offset,
                                 unsigned len, Word *data) noexcept {
  *data = memory.bytes.read(offset, len);
  return AccessStatus::kOk;
}

AccessStatus Storage::writeMemory(Memory &memory, std::uint32_t offset,
                                  unsigned len, Word data) noexcept {
  memory.bytes.write(offset, len, data);
  return AccessStatus::kOk;
}

int Storage::add(AddressSpace &space, std::uint64_t base, std::uint64_t size,
                 bool readable, bool writable, bool executable) noexcept {
  if (count_ == memories_.size() || size == 0 || size > SIZE_MAX) return EINVAL;
  // 先分配后注册；只有两步都成功才递增 count_，保证 clear 枚举有效成员。
  Memory &memory = memories_[count_];
  int rc = memory.bytes.allocate(static_cast<std::size_t>(size));
  if (rc != 0) return rc;
  const unsigned permissions =
      (readable ? static_cast<unsigned>(Permission::kRead) : 0) |
      (writable ? static_cast<unsigned>(Permission::kWrite) : 0) |
      (executable ? static_cast<unsigned>(Permission::kExecute) : 0);
  rc = space.map<Memory, readMemory, writeMemory>(
      base, size, permissions, RegionKind::kMemory, memory);
  if (rc == 0) ++count_;
  return rc;
}

int Storage::initialize(AddressSpace &space) noexcept {
  // 注册顺序稳定，便于地址图审计；未启用组件在预处理阶段完全消失。
  int rc = 0;
#if CONFIG_HAS_MEMORY_RAM
  rc = add(space, CONFIG_MEMORY_RAM_BASE, CONFIG_MEMORY_RAM_SIZE,
           CONFIG_MEMORY_RAM_READABLE, CONFIG_MEMORY_RAM_WRITABLE,
           CONFIG_MEMORY_RAM_EXECUTABLE);
  if (rc != 0) return rc;
#endif
#if CONFIG_HAS_MEMORY_SRAM
  rc = add(space, CONFIG_MEMORY_SRAM_BASE, CONFIG_MEMORY_SRAM_SIZE,
           CONFIG_MEMORY_SRAM_READABLE, CONFIG_MEMORY_SRAM_WRITABLE,
           CONFIG_MEMORY_SRAM_EXECUTABLE);
  if (rc != 0) return rc;
#endif
#if CONFIG_HAS_MEMORY_MROM
  rc = add(space, CONFIG_MEMORY_MROM_BASE, CONFIG_MEMORY_MROM_SIZE,
           CONFIG_MEMORY_MROM_READABLE, CONFIG_MEMORY_MROM_WRITABLE,
           CONFIG_MEMORY_MROM_EXECUTABLE);
  if (rc != 0) return rc;
#endif
#if CONFIG_HAS_MEMORY_FLASH
  rc = add(space, CONFIG_MEMORY_FLASH_BASE, CONFIG_MEMORY_FLASH_SIZE,
           CONFIG_MEMORY_FLASH_READABLE, CONFIG_MEMORY_FLASH_WRITABLE,
           CONFIG_MEMORY_FLASH_EXECUTABLE);
  if (rc != 0) return rc;
#endif
#if CONFIG_HAS_MEMORY_PSRAM
  rc = add(space, CONFIG_MEMORY_PSRAM_BASE, CONFIG_MEMORY_PSRAM_SIZE,
           CONFIG_MEMORY_PSRAM_READABLE, CONFIG_MEMORY_PSRAM_WRITABLE,
           CONFIG_MEMORY_PSRAM_EXECUTABLE);
  if (rc != 0) return rc;
#endif
#if CONFIG_HAS_MEMORY_SDRAM
  rc = add(space, CONFIG_MEMORY_SDRAM_BASE, CONFIG_MEMORY_SDRAM_SIZE,
           CONFIG_MEMORY_SDRAM_READABLE, CONFIG_MEMORY_SDRAM_WRITABLE,
           CONFIG_MEMORY_SDRAM_EXECUTABLE);
  if (rc != 0) return rc;
#endif
  // 创建成功的模型必须能够从 reset vector 取一条完整指令。
  return space.valid(CONFIG_RESET_VECTOR, 4, Permission::kExecute) ? 0 : EINVAL;
}

void Storage::clear() noexcept {
  for (std::size_t i = 0; i < count_; ++i) memories_[i].bytes.clear();
}

int Storage::loadImage(AddressSpace &space, const void *image,
                       std::size_t size) noexcept {
  if (size > CONFIG_IMAGE_MAX_SIZE) return EFBIG;
  if (image == nullptr && size != 0) return EINVAL;
  // 必须先完成全部验证再 clear，避免非法镜像破坏已经装载的内容。
  AddressSpace::RegionView region;
  if (space.resolveRange(CONFIG_IMAGE_LOAD_BASE, size == 0 ? 1 : size,
                         &region) != AccessStatus::kOk ||
      region.kind != RegionKind::kMemory) return EFAULT;
  clear();
  if (size != 0) {
    auto *memory = static_cast<Memory *>(region.context);
    std::memcpy(memory->bytes.data() + CONFIG_IMAGE_LOAD_BASE - region.base,
                image, size);
  }
  return 0;
}

int Storage::debugRead(const AddressSpace &space, std::uint64_t addr,
                       void *buffer, std::size_t size) const noexcept {
  if (buffer == nullptr && size != 0) return EINVAL;
  if (size == 0) return 0;
  AddressSpace::RegionView region;
  if (space.resolveRange(addr, size, &region) != AccessStatus::kOk ||
      region.kind != RegionKind::kMemory) return EFAULT;
  const auto *memory = static_cast<const Memory *>(region.context);
  std::memcpy(buffer, memory->bytes.data() + addr - region.base, size);
  return 0;
}

int Storage::validateReplay(const AddressSpace &space, Address addr,
                            unsigned len, bool *apply) const noexcept {
  if (apply == nullptr || !validWidth(len)) return EINVAL;
  AddressSpace::RegionView region;
  if (space.resolveRange(addr, len, &region) != AccessStatus::kOk) return EINVAL;
  if (region.kind == RegionKind::kMmio) {
    // replay 认可 MMIO store 已经发生，但绝不再次调用设备回调。
    *apply = false;
    return 0;
  }
  if (!hasPermission(region.permissions, Permission::kWrite)) return EINVAL;
  *apply = true;
  return 0;
}

void Storage::replayWrite(const AddressSpace &space, Address addr, unsigned len,
                          Word data) noexcept {
  // 这是 validate-then-commit 的内部提交阶段；公开调用者不能绕过前置验证。
  AddressSpace::RegionView region;
  if (space.resolveRange(addr, len, &region) != AccessStatus::kOk) return;
  auto *memory = static_cast<Memory *>(region.context);
  memory->bytes.write(addr - region.base, len, data);
}

}  // namespace nemu::memory
