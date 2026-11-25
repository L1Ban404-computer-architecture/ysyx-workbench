#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include <riscv_sim_api.h>

#include "core/retire_record.hpp"
#include "device/uart16550.hpp"
#include "memory/storage.hpp"
#include "rtl/harness.hpp"
#include "utils/logger.hpp"

namespace mini_soc::core {

// 独立 NPC 实例把 Verilator 核心接到宿主 RAM 与 UART。模型由 ABI 句柄固定地址持有，
// 地址空间借用存储与设备，Harness 通过总线端口访问地址空间。
class Model {
public:
  /// 建立日志、地址图、设备和 Verilator 模型。每个实例只能初始化一次。
  int initialize(const rv_sim_runtime_config_t &) noexcept;
  /// 装载裸镜像；不隐式复位 CPU，调用顺序由 runner 控制。
  int loadImage(const void *, std::size_t) noexcept;
  /// 复位设备、总线/RTL 和影子架构状态，保留已加载的内存内容。
  void reset() noexcept;
  /// 推进时钟直到恰好一条指令退休，并填充 runner 的退休记录。
  int execute(rv_sim_retire_trace_t *out_retire) noexcept;
  /// 从退休提交维护的影子状态读取 PC/GPR。
  int readRegister(rv_sim_reg_kind_t, std::uint32_t,
                   std::uint64_t *) const noexcept;
  /// 无副作用读取普通存储，MMIO 不可通过此接口访问。
  int readMemory(std::uint64_t, void *, std::size_t) const noexcept;
  /// 在 RTL 释放前将私有性能计数器输出到终端和独立日志。
  void dumpPerformanceCounters() const noexcept;

private:
  utils::Logger logger_;
  memory::AddressSpace address_space_;
  memory::Storage storage_;
  device::Uart16550 uart_;
  rtl::Harness harness_;
  ShadowState shadow_;
  std::string performance_path_;
  bool initialized_ = false;
  bool execution_started_ = false;
};

} // namespace mini_soc::core
