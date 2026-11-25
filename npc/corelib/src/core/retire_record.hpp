#pragma once

#include <array>
#include <cstdint>

#include <riscv_sim_api.h>
#include "config/platform.h"

#include "rtl/get_signals.hpp"

namespace mini_soc::memory {
class AddressSpace;
}

namespace mini_soc::core {

/// 由退休事件逐条维护的最小架构状态镜像。
///
/// RTL 当前没有随机读取 PC/GPR 的调试端口，runner 的调试接口因此读取此结构。
/// 它只在指令退休后更新，不试图反映流水线中的推测状态。
struct ShadowState {
  std::uint32_t pc = CONFIG_RESET_VECTOR;
  std::array<std::uint32_t, CONFIG_GPR_COUNT> gpr{};

  void reset() noexcept;
};

/// 将 RTL 退休端口转换为 runner ABI 的退休记录，并标注 MMIO 的差分跳过策略。
void buildRetireRecord(const rtl::RetireSignals &, const memory::AddressSpace &,
                      rv_sim_retire_trace_t *out_retire) noexcept;
/// 根据退休记录更新影子 PC/GPR。
void commitRetireRecord(const rv_sim_retire_trace_t &, ShadowState &) noexcept;

} // namespace mini_soc::core
