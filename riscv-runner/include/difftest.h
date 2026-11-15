#pragma once

#include <cstdint>

#include "riscv_sim_api.h"

/** @brief 一项具有比较语义的退休字段差异。 */
struct DifftestMismatch {
  const char *field = nullptr;
  uint64_t dut_value = 0;
  uint64_t ref_value = 0;
};

/** @brief 退休轨迹比较结果；不一致时携带首个差异。 */
struct TraceCompareResult {
  bool matched = true;
  DifftestMismatch mismatch = {};
};

/** @brief 比较 DUT 与 reference 的架构可见退休行为，不产生日志副作用。 */
TraceCompareResult CompareTrace(const rv_sim_retire_trace_t &dut,
                                const rv_sim_retire_trace_t &ref);
