#pragma once

#include <cstdint>

#include "device/device_mode.hpp"
#include "memory/address_space.hpp"

namespace nemu::device {

/// riscv-core 内建 CLINT 的最小 mtime 模型。
///
/// 功能模式每退休一条指令递增一次 64 位计数器；REF/replay 模式只保留被动
/// 只读地址窗口。当前契约不包含 mtimecmp、msip 或定时器中断。
class Clint {
 public:
  /// 校验 64 位 mtime 布局并注册只读 MMIO 窗口。
  int initialize(memory::AddressSpace &space, DeviceMode mode) noexcept;
  /// 将功能模式计数器恢复为零。
  void reset() noexcept { mtime_ = 0; }
  /// 提交一条已退休指令；replay 模式不推进计数器。
  void update() noexcept;

 private:
  static memory::AccessStatus read(Clint &, std::uint32_t, unsigned,
                                   Word *) noexcept;

  std::uint64_t mtime_ = 0;
  bool functional_ = false;
};

}  // namespace nemu::device
