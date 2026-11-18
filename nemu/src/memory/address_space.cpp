#include "memory/address_space.hpp"

#include <cerrno>

namespace nemu::memory {
namespace {

constexpr bool validWidth(unsigned len) noexcept {
  // RV32 当前总线只公开 byte/halfword/word 三种访问宽度。
  return len == 1 || len == 2 || len == 4;
}

constexpr bool hasPermission(unsigned permissions, Permission permission) noexcept {
  return (permissions & static_cast<unsigned>(permission)) != 0;
}

}  // namespace

const AddressSpace::Region *AddressSpace::findContaining(
    std::uint64_t addr) const noexcept {
  // 平台区域数量是个位数；连续数组线性扫描具有良好的局部性且没有动态分配。
  for (std::size_t i = 0; i < count_; ++i) {
    const Region &region = regions_[i];
    if (addr >= region.base && addr - region.base < region.size) return &region;
  }
  return nullptr;
}

int AddressSpace::mapRaw(std::uint64_t base, std::uint64_t size,
                         unsigned permissions, RegionKind kind, ReadFn read,
                         WriteFn write, void *context) noexcept {
  // 先验证数值范围和权限/回调一致性，再做重叠检测，失败时区域表保持不变。
  constexpr unsigned kValid = static_cast<unsigned>(Permission::kRead) |
                              static_cast<unsigned>(Permission::kWrite) |
                              static_cast<unsigned>(Permission::kExecute);
  if (context == nullptr || permissions == 0 || (permissions & ~kValid) != 0 ||
      base > UINT32_MAX || size == 0 || size > UINT32_MAX ||
      base + size > std::uint64_t{UINT32_MAX} + 1 ||
      ((permissions & (static_cast<unsigned>(Permission::kRead) |
                       static_cast<unsigned>(Permission::kExecute))) != 0 &&
       read == nullptr) ||
      ((permissions & static_cast<unsigned>(Permission::kWrite)) != 0 &&
       write == nullptr) || count_ == regions_.size()) return EINVAL;

  const std::uint64_t end = base + size;
  // 使用半开区间 [base, end)；相邻区域合法，任何非空交集均拒绝。
  for (std::size_t i = 0; i < count_; ++i) {
    const std::uint64_t other_end =
        static_cast<std::uint64_t>(regions_[i].base) + regions_[i].size;
    if (base < other_end && regions_[i].base < end) return EINVAL;
  }
  regions_[count_++] = Region{static_cast<Address>(base),
                             static_cast<std::uint32_t>(size), permissions,
                             kind, read, write, context};
  return 0;
}

const AddressSpace::Region *AddressSpace::resolve(
    Address addr, unsigned len, Permission permission,
    AccessStatus *status) const noexcept {
  // 错误分类顺序是 ABI 行为的一部分：先宽度，再映射，再跨界，最后权限。
  if (!validWidth(len)) {
    *status = AccessStatus::kInvalidSize;
    return nullptr;
  }
  const Region *region = findContaining(addr);
  if (region == nullptr) {
    *status = AccessStatus::kUnmapped;
    return nullptr;
  }
  if (static_cast<std::uint64_t>(addr) - region->base + len > region->size) {
    *status = AccessStatus::kCrossBoundary;
    return nullptr;
  }
  if (!hasPermission(region->permissions, permission)) {
    *status = AccessStatus::kPermissionDenied;
    return nullptr;
  }
  *status = AccessStatus::kOk;
  return region;
}

AccessStatus AddressSpace::read(Address addr, unsigned len,
                                Permission permission, Word *data,
                                RegionKind *kind) noexcept {
  if (data == nullptr || kind == nullptr) return AccessStatus::kDeviceRejected;
  if (permission != Permission::kRead && permission != Permission::kExecute) {
    return AccessStatus::kPermissionDenied;
  }
  AccessStatus status;
  const Region *region = resolve(addr, len, permission, &status);
  if (region == nullptr) return status;
  *kind = region->kind;
  return region->read(region->context, addr - region->base, len, data);
}

AccessStatus AddressSpace::write(Address addr, unsigned len, Word data,
                                 RegionKind *kind) noexcept {
  if (kind == nullptr) return AccessStatus::kDeviceRejected;
  AccessStatus status;
  const Region *region = resolve(addr, len, Permission::kWrite, &status);
  if (region == nullptr) return status;
  *kind = region->kind;
  return region->write(region->context, addr - region->base, len, data);
}

AccessStatus AddressSpace::resolveRange(std::uint64_t addr, std::size_t size,
                                        RegionView *out) const noexcept {
  // resolveRange 面向宿主侧批量操作，size 不受 CPU 访问宽度限制。
  if (out == nullptr || size == 0 || addr > UINT32_MAX) {
    return AccessStatus::kUnmapped;
  }
  const Region *region = findContaining(addr);
  if (region == nullptr) return AccessStatus::kUnmapped;
  if (size > region->size || addr - region->base > region->size - size) {
    return AccessStatus::kCrossBoundary;
  }
  *out = RegionView{region->base, region->size, region->permissions,
                    region->kind, region->context};
  return AccessStatus::kOk;
}

bool AddressSpace::valid(Address addr, unsigned len,
                         Permission permission) const noexcept {
  AccessStatus status;
  return resolve(addr, len, permission, &status) != nullptr;
}

}  // namespace nemu::memory
