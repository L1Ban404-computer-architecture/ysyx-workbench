#pragma once

#include <cstdint>
#include <optional>

#include "riscv_sim_api.h"

class LoadedModel;

// 按固定字段顺序发现的首个退休差异。
struct DifftestMismatch {
  const char *field = nullptr;
  uint64_t dut_value = 0;
  uint64_t ref_value = 0;
};

// 参考模型推进或比较失败时供最终报告使用的信息。
struct DifftestFailure {
  const char *reason = nullptr;
  const char *diagnostic = nullptr; // 参考模型未产生退休记录时的说明
  std::optional<rv_sim_retire_trace_t> ref_retire; // 参考模型产生的原始记录
  std::optional<DifftestMismatch> mismatch; // 两条有效记录的首个差异
};

// 比较一条 DUT 退休记录，或按 skip_difftest 同步参考模型。
// 失败时返回诊断，成功时返回空值。
std::optional<DifftestFailure>
CheckReference(LoadedModel &ref, const rv_sim_retire_trace_t &dut_retire);
