#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "core/platform_config.hpp"
#include "core/types.hpp"

namespace nemu::memory {

/// 地址区域权限位。接口每次只检查一种访问意图，区域可按位组合多个权限。
enum class Permission : unsigned {
  kRead = 1u << 0,
  kWrite = 1u << 1,
  kExecute = 1u << 2,
};

/// 将两个权限组合成区域注册接口使用的位掩码。
constexpr unsigned operator|(Permission lhs, Permission rhs) noexcept {
  return static_cast<unsigned>(lhs) | static_cast<unsigned>(rhs);
}

/// 区分无副作用普通存储和可能产生外部行为的 MMIO。
enum class RegionKind { kMemory, kMmio };

/// 总线访问的精确结果。ISA 根据结果产生 trap，AddressSpace 本身不修改 CPU 状态。
enum class AccessStatus {
  kOk,
  kInvalidSize,
  kUnmapped,
  kCrossBoundary,
  kPermissionDenied,
  kDeviceRejected,
};

class AddressSpace {
 public:
  /// 区域回调采用静态函数指针，避免虚调用和 std::function 分配。
  using ReadFn = AccessStatus (*)(void *, std::uint32_t, unsigned,
                                  Word *) noexcept;
  using WriteFn = AccessStatus (*)(void *, std::uint32_t, unsigned,
                                   Word) noexcept;

  /// 仅供镜像、调试和 replay 使用的已解析区域视图。
  /// context 的动态类型由 RegionKind 及注册者约定，不能跨区域生命周期保存。
  struct RegionView {
    Address base = 0;
    std::uint32_t size = 0;
    unsigned permissions = 0;
    RegionKind kind = RegionKind::kMemory;
    void *context = nullptr;
  };

  /// 注册一个具体后端。模板负责生成类型擦除 thunk，设备无需直接转换 void*。
  ///
  /// base/size 必须完整落在 32 位地址空间，区域不得重叠，权限必须与回调匹配。
  /// 成功返回 0，配置非法、区域表已满或区域重叠返回 EINVAL。
  template <typename T,
            AccessStatus (*Read)(T &, std::uint32_t, unsigned, Word *) noexcept,
            AccessStatus (*Write)(T &, std::uint32_t, unsigned, Word) noexcept>
  int map(std::uint64_t base, std::uint64_t size, unsigned permissions,
          RegionKind kind, T &context) noexcept {
    return mapRaw(base, size, permissions, kind,
                  Read == nullptr ? nullptr : &readThunk<T, Read>,
                  Write == nullptr ? nullptr : &writeThunk<T, Write>,
                  &context);
  }

  /// 执行 CPU 读或取指。len 仅允许 1/2/4，成功时同时返回区域类型。
  AccessStatus read(Address addr, unsigned len, Permission permission,
                    Word *data, RegionKind *kind) noexcept;
  /// 执行 CPU 写。地址对齐由 ISA 检查，本层只检查宽度、范围和权限。
  AccessStatus write(Address addr, unsigned len, Word data,
                     RegionKind *kind) noexcept;
  /// 将任意长度的连续范围解析为单一区域，不调用后端，因而不会触发 MMIO。
  AccessStatus resolveRange(std::uint64_t addr, std::size_t size,
                            RegionView *out) const noexcept;
  /// 判断一次 CPU 风格访问是否映射、未跨界且拥有指定权限。
  bool valid(Address addr, unsigned len, Permission permission) const noexcept;

 private:
  struct Region {
    Address base = 0;
    std::uint32_t size = 0;
    unsigned permissions = 0;
    RegionKind kind = RegionKind::kMemory;
    ReadFn read = nullptr;
    WriteFn write = nullptr;
    void *context = nullptr;
  };

  template <typename T,
            AccessStatus (*Read)(T &, std::uint32_t, unsigned, Word *) noexcept>
  static AccessStatus readThunk(void *context, std::uint32_t offset,
                                unsigned len, Word *data) noexcept {
    return Read(*static_cast<T *>(context), offset, len, data);
  }

  template <typename T,
            AccessStatus (*Write)(T &, std::uint32_t, unsigned, Word) noexcept>
  static AccessStatus writeThunk(void *context, std::uint32_t offset,
                                 unsigned len, Word data) noexcept {
    return Write(*static_cast<T *>(context), offset, len, data);
  }

  int mapRaw(std::uint64_t base, std::uint64_t size, unsigned permissions,
             RegionKind kind, ReadFn read, WriteFn write,
             void *context) noexcept;
  const Region *findContaining(std::uint64_t addr) const noexcept;
  const Region *resolve(Address addr, unsigned len, Permission permission,
                        AccessStatus *status) const noexcept;

  // 容量由平台契约在编译期精确推导；线性表规模很小，避免更复杂索引结构的成本。
  std::array<Region, platform::kAddressRegionCount> regions_{};
  std::size_t count_ = 0;
};

}  // namespace nemu::memory
