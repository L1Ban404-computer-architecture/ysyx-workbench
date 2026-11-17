#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "bus/core_bus.hpp"
#include "config/contract.hpp"

namespace mini_soc::memory {

/// 地址区域权限位。一个区域可通过按位或组合多个权限。
enum class Permission : unsigned {
  kRead = 1u << 0,
  kWrite = 1u << 1,
  kExecute = 1u << 2,
};

constexpr unsigned operator|(Permission lhs, Permission rhs) noexcept {
  return static_cast<unsigned>(lhs) | static_cast<unsigned>(rhs);
}

/// 固定容量的 32 位物理地址空间与单拍总线事务分发器。
///
/// 区域使用半开区间且不得重叠；每次访问必须完整落入单一区域。映射阶段验证权限
/// 与回调的一致性，访问阶段统一执行对齐、越界、权限及 MMIO 取指检查。
class AddressSpace {
public:
  /// 区域回调接收相对区域基址的字节偏移，并返回细分的总线状态。
  using ReadFn = bus::AccessStatus (*)(void *, std::uint32_t, bus::TransferSize,
                                       std::uint32_t *) noexcept;
  using WriteFn = bus::AccessStatus (*)(void *, std::uint32_t,
                                        bus::TransferSize, std::uint32_t,
                                        std::uint8_t) noexcept;

  struct RegionView {
    std::uint32_t base = 0;
    std::uint32_t size = 0;
    unsigned permissions = 0;
    bus::RegionKind kind = bus::RegionKind::kMemory;
    void *context = nullptr;
  };

  /// 将类型安全的设备/存储回调映射进 32 位物理地址空间。
  ///
  /// Read/Write 可在编译期传入 nullptr，但只允许对应权限未启用时为空。AddressSpace
  /// 不取得 context 所有权，T 对象的地址与生命周期必须在映射后保持稳定。
  /// 成功返回 0；参数非法、区域重叠或静态区域表已满时返回 EINVAL。
  template <typename T,
            bus::AccessStatus (*Read)(T &, std::uint32_t, bus::TransferSize,
                                      std::uint32_t *) noexcept,
            bus::AccessStatus (*Write)(T &, std::uint32_t, bus::TransferSize,
                                       std::uint32_t, std::uint8_t) noexcept>
  int map(std::uint64_t base, std::uint64_t size, unsigned permissions,
          bus::RegionKind kind, T &context) noexcept {
    return mapRaw(base, size, permissions, kind,
                  Read == nullptr ? nullptr : &readThunk<T, Read>,
                  Write == nullptr ? nullptr : &writeThunk<T, Write>, &context);
  }

  /// 执行一个自然对齐的 byte/half/word 事务并分发到唯一命中的区域。
  bus::Response access(const bus::Request &request) noexcept;
  /// 查找完整覆盖 [addr, addr + size) 的单一区域；不允许跨区域拼接访问。
  bus::AccessStatus resolveRange(std::uint64_t addr, std::size_t size,
                                 RegionView *out) const noexcept;
  /// 判断范围是否完整映射且具备指定权限。
  bool valid(std::uint32_t addr, std::size_t size,
             Permission permission) const noexcept;
  /// 判断范围是否完整落在已注册的 MMIO 映射中。
  bool isMmio(std::uint32_t addr, std::size_t size) const noexcept;
  /// 返回供 RTL 桥接器调用的无所有权总线目标。
  bus::TargetRef target() noexcept;

private:
  struct Region {
    std::uint32_t base = 0;
    std::uint32_t size = 0;
    unsigned permissions = 0;
    bus::RegionKind kind = bus::RegionKind::kMemory;
    ReadFn read = nullptr;
    WriteFn write = nullptr;
    void *context = nullptr;
  };

  template <typename T, bus::AccessStatus (*Read)(T &, std::uint32_t,
                                                  bus::TransferSize,
                                                  std::uint32_t *) noexcept>
  static bus::AccessStatus readThunk(void *context, std::uint32_t offset,
                                     bus::TransferSize size,
                                     std::uint32_t *data) noexcept {
    // 将 map() 保存的类型擦除 context 恢复为具体设备类型。
    return Read(*static_cast<T *>(context), offset, size, data);
  }
  template <typename T,
            bus::AccessStatus (*Write)(T &, std::uint32_t, bus::TransferSize,
                                       std::uint32_t, std::uint8_t) noexcept>
  static bus::AccessStatus writeThunk(void *context, std::uint32_t offset,
                                      bus::TransferSize size,
                                      std::uint32_t data,
                                      std::uint8_t strobes) noexcept {
    return Write(*static_cast<T *>(context), offset, size, data, strobes);
  }

  int mapRaw(std::uint64_t, std::uint64_t, unsigned, bus::RegionKind, ReadFn,
             WriteFn, void *) noexcept;
  static bus::Response accessThunk(void *, const bus::Request &) noexcept;
  const Region *find(std::uint64_t addr) const noexcept;

  std::array<Region,
             config::kAddressRegionCount == 0 ? 1 : config::kAddressRegionCount>
      regions_{};
  /// 已使用的前缀长度；区域无需排序，契约规模很小，线性查找更简单且确定。
  std::size_t count_ = 0;
};

} // namespace mini_soc::memory
