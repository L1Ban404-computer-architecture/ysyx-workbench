#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "core/platform_config.hpp"
#include "memory/address_space.hpp"
#include "memory/backing.hpp"

namespace nemu::memory {

/// 普通存储区域的所有者及宿主侧访问入口。
///
/// Storage 只拥有 RAM/ROM/Flash 等字节后端；设备由 DeviceManager 持有。CPU 访问、
/// 镜像加载、调试读取和行为回放都复用同一 AddressSpace 区域表。
class Storage {
 public:
  /// 按生成契约分配并注册所有启用的普通存储区域，同时验证 reset vector 可取指。
  int initialize(AddressSpace &space) noexcept;
  /// 清零所有普通存储区域，不影响地址映射。
  void clear() noexcept;
  /// 清空存储后将镜像装入 CONFIG_IMAGE_LOAD_BASE；不修改 CPU/设备状态。
  int loadImage(AddressSpace &space, const void *image, std::size_t size) noexcept;
  /// 无副作用地读取一个完全位于单个普通存储区域内的连续范围。
  int debugRead(const AddressSpace &space, std::uint64_t addr, void *buffer,
                std::size_t size) const noexcept;
  /// 验证 replay store。成功时 apply 指示应写普通存储还是忽略 MMIO 副作用。
  int validateReplay(const AddressSpace &space, Address addr, unsigned len,
                     bool *apply) const noexcept;
  /// 提交已经 validateReplay 验证过的普通存储写入。
  void replayWrite(const AddressSpace &space, Address addr, unsigned len,
                   Word data) noexcept;

 private:
  struct Memory {
    ByteBacking bytes;
  };

  static AccessStatus readMemory(Memory &memory, std::uint32_t offset,
                                 unsigned len, Word *data) noexcept;
  static AccessStatus writeMemory(Memory &memory, std::uint32_t offset,
                                  unsigned len, Word data) noexcept;
  int add(AddressSpace &space, std::uint64_t base, std::uint64_t size,
          bool readable, bool writable, bool executable) noexcept;

  std::array<Memory, platform::kMemoryRegionCount> memories_{};
  std::size_t count_ = 0;
};

}  // namespace nemu::memory
