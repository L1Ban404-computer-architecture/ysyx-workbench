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

// SoC 模型持有 Flash 镜像和 Verilator 后端。RAM 与外设由 RTL 实现，
// runner 通过退休记录观察架构行为，调试器从退休记录维护的影子读取 PC/GPR。
class Model {
 public:
  ~Model();
  /// 创建底层 Verilator 实例。当前实现只接受 DUT 角色。
  int initialize(const rv_sim_runtime_config_t &) noexcept;
  /// 原子替换当前 Flash 镜像；镜像大小受 runner 契约限制。
  int loadImage(const void *, std::size_t) noexcept;
  /// 复位 RTL 与架构影子状态，保留已加载的 Flash 镜像。
  void reset() noexcept;
  /// 推进 RTL，直至一条指令退休或达到单指令超时上限。
  int execute(rv_sim_retire_trace_t *out_retire) noexcept;
  /// 读取退休边界上的影子 PC 或通用寄存器。
  int readRegister(rv_sim_reg_kind_t, std::uint32_t,
                   std::uint64_t *) const noexcept;
  /// 保留 ABI 所需入口；本模型不提供无副作用的宿主内存读取。
  int readMemory(std::uint64_t, void *, std::size_t) const noexcept;
  /// 在 RTL 释放前将私有性能计数器输出到终端和独立日志。
  void dumpPerformanceCounters() const noexcept;

 private:
  /// 恢复与硬件复位值一致的架构影子状态。
  void resetShadow() noexcept;
  /// 将 RTL 层的紧凑退休事件转换为runner ABI 的退休记录。
  void buildRetireRecord(const RetireEvent &,
                         rv_sim_retire_trace_t *out_retire) const noexcept;
  /// 在一条指令退休后提交 PC 与 GPR 调试影子。
  void commitRetireRecord(const rv_sim_retire_trace_t &) noexcept;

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
