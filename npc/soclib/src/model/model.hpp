#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <riscv_sim_api.h>
#include "model/platform.h"

#include "verilator/backend.hpp"

namespace ysyx_soc {

/**
 * @brief 面向 runner 的单个 ysyxSoC DUT 实例。
 *
 * Model 是 ABI 层与 Verilator 层之间唯一的有状态对象，负责：
 *
 * 1. 持有当前实例的 Flash 镜像；
 * 2. 驱动 RTL，直到恰好观察到一条退休指令；
 * 3. 将 RTL 退休事件转换成 runner 规定的 trace；
 * 4. 维护仅用于调试读取的 PC、GPR 和 CSR 影子状态。
 *
 * SRAM、PSRAM、SDRAM 和外设仍由 RTL 实现，本类不会为它们建立宿主侧
 * 镜像，也不会绕过 RTL 直接执行访存副作用。
 */
class Model {
 public:
  ~Model();
  /// 创建底层 Verilator 实例。当前实现只接受 DUT 角色。
  int initialize(const rv_sim_runtime_config_t &) noexcept;
  /// 原子替换当前 Flash 镜像；镜像大小受 runner 契约限制。
  int loadImage(const void *, std::size_t) noexcept;
  /// 复位 RTL 与建筑态影子状态，但保留已经加载的 Flash 镜像。
  void reset() noexcept;
  /// 推进 RTL，直至一条指令退休或达到单指令超时上限。
  int execute(rv_sim_retire_trace_t *) noexcept;
  /// 读取退休边界上的影子 PC 或通用寄存器。
  int readRegister(rv_sim_reg_kind_t, std::uint32_t,
                   std::uint64_t *) const noexcept;
  /// 保留 ABI 所需入口；本模型不提供无副作用的宿主内存读取。
  int readMemory(std::uint64_t, void *, std::size_t) const noexcept;
  /// 在 RTL 释放前将私有性能计数器输出到终端和独立日志。
  void dumpPerformanceCounters() const noexcept;

 private:
  /// 恢复与硬件复位值一致的建筑态影子状态。
  void resetShadow() noexcept;
  /// 将 RTL 层的紧凑退休事件转换为稳定的 runner ABI trace。
  void buildTrace(const RetireEvent &, rv_sim_retire_trace_t *) const noexcept;
  /// 在一条指令退休后提交 PC 与 GPR 调试影子。
  void commitTrace(const rv_sim_retire_trace_t &) noexcept;

  // Flash 是本适配层唯一保存的宿主侧存储；容量等于实际镜像大小。
  std::vector<std::uint8_t> flash_;
  // RTL 生命周期和时钟推进由 VerilatorBackend 统一封装。
  VerilatorBackend rtl_;
  // 以下字段只反映最后一次退休边界，不能替代 RTL 内部实时状态。
  std::uint32_t pc_ = CONFIG_RESET_VECTOR;
  std::array<std::uint32_t, CONFIG_GPR_COUNT> gpr_{};
  std::string performance_path_;
  // 防止在 Verilator 对象尚未创建时调用其他成员函数。
  bool initialized_ = false;
  bool execution_started_ = false;
  bool quit_pending_ = false;
};

}  // namespace ysyx_soc
