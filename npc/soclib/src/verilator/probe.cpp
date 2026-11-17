#include "probe.hpp"

#include "Vtop.h"
#include "Vtop___024root.h"

#include "model/rtl_event.hpp"

namespace ysyx_soc::rtl_probe {

bool sampleRetire(const Vtop &top, RetireEvent *out) noexcept {
  if (out == nullptr)
    return false;
  const auto &rtl = *top.rootp;
#define RETIRE(name)                                                         \
  rtl.ysyxSoCFull__DOT__asic__DOT__cpu__DOT__cpu__DOT__debug_retire_##name
#define RETIRE_VALID                                                         \
  rtl.ysyxSoCFull__DOT__asic__DOT__cpu__DOT__cpu__DOT__core_retire_valid
  if (RETIRE_VALID == 0)
    return false;
  *out = {RETIRE(pc),
          RETIRE(instr),
          RETIRE(instid),
          RETIRE(gpr_we) != 0,
          RETIRE(gpr_waddr),
          RETIRE(gpr_wdata),
          RETIRE(mem_op),
          RETIRE(mem_size),
          RETIRE(mem_addr),
          RETIRE(mem_data),
          RETIRE(redirect_valid) != 0,
          RETIRE(redirect_target),
          RETIRE(mstatus),
          RETIRE(mtvec),
          RETIRE(mepc),
          RETIRE(mcause),
          RETIRE(mtval)};
#undef RETIRE_VALID
#undef RETIRE
  return true;
}

bool samplePerformanceCounters(const Vtop &top,
                               PerformanceCounters *out) noexcept {
  if (out == nullptr)
    return false;
  const auto &rtl = *top.rootp;
#define PERF(name)                                                          \
  rtl.ysyxSoCFull__DOT__asic__DOT__cpu__DOT__cpu__DOT__debug_perf_##name
  out->cycle_count = PERF(cycle_count);
  out->instret_count = PERF(instret_count);
  out->redirect_count = PERF(redirect_count);
  out->if_local_stall_cycle_count = PERF(if_local_stall_cycle_count);

  for (unsigned i = 0; i < kPerfClassCount; ++i) {
    out->classes[i] = {PERF(class_instret_count)[i],
                       PERF(class_id_local_stall_cycle_count)[i],
                       PERF(class_ex_local_stall_cycle_count)[i],
                       PERF(class_mem_local_stall_cycle_count)[i],
                       PERF(class_wb_local_stall_cycle_count)[i]};
  }

  out->imem = {PERF(imem_response_count), PERF(imem_latency_cycle_sum),
               PERF(imem_request_stall_cycle_count), PERF(imem_response_stall_cycle_count)};
  out->dmem = {PERF(dmem_response_count), PERF(dmem_latency_cycle_sum),
               PERF(dmem_request_stall_cycle_count), PERF(dmem_response_stall_cycle_count)};
  out->icache = {PERF(icache_request_count), PERF(icache_hit_count),
                 PERF(icache_hit_response_count), PERF(icache_hit_latency_cycle_sum),
                 PERF(icache_miss_response_count), PERF(icache_miss_latency_cycle_sum)};
#undef PERF
  return true;
}

}  // namespace ysyx_soc::rtl_probe
