#include "rtl/get_signals.hpp"

#include "Vtop.h"

namespace mini_soc::rtl {

bool readRetireSignals(const Vtop &top, RetireSignals &out) noexcept {
  if (top.debug_retire_valid == 0) return false;

#define RETIRE(name) top.debug_retire_##name

  out = {RETIRE(pc),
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
#undef RETIRE
  return true;
}

bool readPerformanceCounters(const Vtop &top,
                             PerformanceCounters &out) noexcept {
#define PERF(name) top.performance_##name
  out.cycle_count = PERF(cycle_count);
  out.instret_count = PERF(instret_count);
  out.redirect_count = PERF(redirect_count);
  out.if_local_stall_cycle_count = PERF(if_local_stall_cycle_count);

  for (unsigned i = 0; i < kPerfClassCount; ++i) {
    out.classes[i] = {PERF(class_instret_count)[i],
                      PERF(class_id_local_stall_cycle_count)[i],
                      PERF(class_ex_local_stall_cycle_count)[i],
                      PERF(class_mem_local_stall_cycle_count)[i],
                      PERF(class_wb_local_stall_cycle_count)[i]};
  }

  out.imem = {PERF(imem_response_count), PERF(imem_latency_cycle_sum),
              PERF(imem_request_stall_cycle_count), PERF(imem_response_stall_cycle_count)};
  out.dmem = {PERF(dmem_response_count), PERF(dmem_latency_cycle_sum),
              PERF(dmem_request_stall_cycle_count), PERF(dmem_response_stall_cycle_count)};
#undef PERF
  return true;
}

} // namespace mini_soc::rtl
