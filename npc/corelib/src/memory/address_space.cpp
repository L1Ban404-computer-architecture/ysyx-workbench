#include "memory/address_space.hpp"

#include <cerrno>
#include <climits>

namespace mini_soc::memory {
namespace {

constexpr unsigned kRead = static_cast<unsigned>(Permission::kRead);
constexpr unsigned kWrite = static_cast<unsigned>(Permission::kWrite);
constexpr unsigned kExecute = static_cast<unsigned>(Permission::kExecute);

} // namespace

const AddressSpace::Region *
AddressSpace::find(std::uint64_t addr) const noexcept {
  // 使用 addr - base < size 可避免计算 base + size 时的加法溢出。
  for (std::size_t i = 0; i < count_; ++i) {
    if (addr >= regions_[i].base && addr - regions_[i].base < regions_[i].size)
      return &regions_[i];
  }
  return nullptr;
}

int AddressSpace::mapRaw(std::uint64_t base, std::uint64_t size,
                         unsigned permissions, bus::RegionKind kind,
                         ReadFn read, WriteFn write, void *context) noexcept {
  constexpr unsigned kValid = kRead | kWrite | kExecute;
  // 区域必须完整落入 32 位物理地址空间；启用的权限必须具有相应回调。
  if (context == nullptr || permissions == 0 || (permissions & ~kValid) != 0 ||
      base > UINT32_MAX || size == 0 || size > UINT32_MAX ||
      base + size > std::uint64_t{UINT32_MAX} + 1 ||
      ((permissions & (kRead | kExecute)) != 0 && read == nullptr) ||
      ((permissions & kWrite) != 0 && write == nullptr) ||
      count_ == regions_.size())
    return EINVAL;
  const std::uint64_t end = base + size;
  // 半开区间 [base, end) 重叠判定；相邻区域允许首尾相接。
  for (std::size_t i = 0; i < count_; ++i) {
    const std::uint64_t other_end =
        static_cast<std::uint64_t>(regions_[i].base) + regions_[i].size;
    if (base < other_end && regions_[i].base < end)
      return EINVAL;
  }
  regions_[count_++] = {static_cast<std::uint32_t>(base),
                        static_cast<std::uint32_t>(size),
                        permissions,
                        kind,
                        read,
                        write,
                        context};
  return 0;
}

bus::Response AddressSpace::access(const bus::Request &request) noexcept {
  const unsigned bytes = bus::transferBytes(request.size);
  if (bytes == 0 || (request.addr & (bytes - 1)) != 0)
    return {0, bus::AccessStatus::kMisaligned};
  if (request.instruction &&
      (request.write || request.size != bus::TransferSize::kWord))
    return {0, bus::AccessStatus::kPermissionDenied};
  const Region *region = find(request.addr);
  if (region == nullptr)
    return {0, bus::AccessStatus::kUnmapped};
  if (static_cast<std::uint64_t>(request.addr) - region->base + bytes >
      region->size)
    return {0, bus::AccessStatus::kCrossBoundary, region->kind};
  // 取指优先要求 X；显式写请求要求 W；其它数据访问要求 R。
  const unsigned required = request.instruction ? kExecute
                            : request.write     ? kWrite
                                                : kRead;
  if ((region->permissions & required) == 0 ||
      (request.instruction && region->kind != bus::RegionKind::kMemory)) {
    return {0, bus::AccessStatus::kPermissionDenied, region->kind};
  }
  const std::uint32_t offset = request.addr - region->base;
  const unsigned lane = request.addr & 3u;
  const std::uint8_t local_mask =
      static_cast<std::uint8_t>((1u << bytes) - 1u);
  const std::uint8_t bus_mask =
      static_cast<std::uint8_t>(local_mask << lane);
  if (request.write) {
    if ((request.wstrb & ~bus_mask) != 0)
      return {0, bus::AccessStatus::kDeviceRejected, region->kind};
    // instruction+write 是非法组合；即使区域可执行也不能经取指口写入。
    if (request.instruction || region->write == nullptr)
      return {0, bus::AccessStatus::kPermissionDenied, region->kind};
    // CoreBus 允许全零 WSTRB；它是成功但不产生设备副作用的空写。
    if (request.wstrb == 0)
      return {0, bus::AccessStatus::kOk, region->kind};
    return {
        0,
        region->write(region->context, offset, request.size,
                      request.wdata >> (8 * lane),
                      static_cast<std::uint8_t>(request.wstrb >> lane)),
        region->kind};
  }
  std::uint32_t data = 0;
  if (region->read == nullptr)
    return {0, bus::AccessStatus::kDeviceRejected, region->kind};
  const bus::AccessStatus status =
      region->read(region->context, offset, request.size, &data);
  // 失败响应的数据固定清零，避免调用方误用设备留下的未定义输出。
  data &= bytes == 4 ? UINT32_MAX : (1u << (8 * bytes)) - 1u;
  return {status == bus::AccessStatus::kOk ? data << (8 * lane) : 0, status,
          region->kind};
}

bus::AccessStatus AddressSpace::resolveRange(std::uint64_t addr,
                                             std::size_t size,
                                             RegionView *out) const noexcept {
  if (out == nullptr || size == 0 || addr > UINT32_MAX)
    return bus::AccessStatus::kUnmapped;
  const Region *region = find(addr);
  if (region == nullptr)
    return bus::AccessStatus::kUnmapped;
  // 先比较 size，再做 region->size - size，避免 size_t 下溢。
  if (size > region->size || addr - region->base > region->size - size)
    return bus::AccessStatus::kCrossBoundary;
  *out = {region->base, region->size, region->permissions, region->kind,
          region->context};
  return bus::AccessStatus::kOk;
}

bool AddressSpace::valid(std::uint32_t addr, std::size_t size,
                         Permission permission) const noexcept {
  RegionView view;
  return resolveRange(addr, size, &view) == bus::AccessStatus::kOk &&
         (view.permissions & static_cast<unsigned>(permission)) ==
             static_cast<unsigned>(permission);
}

bool AddressSpace::isMmio(std::uint32_t addr, std::size_t size) const noexcept {
  RegionView view;
  return resolveRange(addr, size, &view) == bus::AccessStatus::kOk &&
         view.kind == bus::RegionKind::kMmio;
}

bus::Response AddressSpace::accessThunk(void *context,
                                        const bus::Request &request) noexcept {
  return static_cast<AddressSpace *>(context)->access(request);
}

bus::TargetRef AddressSpace::target() noexcept { return {this, accessThunk}; }

} // namespace mini_soc::memory
