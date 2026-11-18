#include "difftest.h"

namespace {

uint32_t MemoryDataMask(uint8_t size) {
  switch (size) {
    case 1: return UINT8_MAX;
    case 2: return UINT16_MAX;
    case 4: return UINT32_MAX;
    default: return 0;
  }
}

template <typename T>
TraceCompareResult CompareField(const char *name, T dut, T ref) {
  if (dut == ref) return {};
  return {false,
          {name, static_cast<uint64_t>(dut), static_cast<uint64_t>(ref)}};
}

}  // namespace

TraceCompareResult CompareTrace(const rv_sim_retire_trace_t &dut,
                                const rv_sim_retire_trace_t &ref) {
  TraceCompareResult result = CompareField("pc", dut.pc, ref.pc);
  if (!result.matched) return result;
  result = CompareField("instr", dut.instr, ref.instr);
  if (!result.matched) return result;

  // skip_difftest 和 instid 用于 runner 控制/诊断，不属于待比较的架构状态。
  // 异常结果通过控制流重定向和 CSR 状态进行比较。
  result = CompareField("gpr_we", dut.gpr_we, ref.gpr_we);
  if (!result.matched) return result;
  if (dut.gpr_we != 0) {
    result = CompareField("gpr_waddr", dut.gpr_waddr, ref.gpr_waddr);
    if (!result.matched) return result;
    result = CompareField("gpr_wdata", dut.gpr_wdata, ref.gpr_wdata);
    if (!result.matched) return result;
  }

  result = CompareField("mem_op", dut.mem_op, ref.mem_op);
  if (!result.matched) return result;
  if (dut.mem_op != RV_SIM_MEM_NONE) {
    result = CompareField("mem_size", dut.mem_size, ref.mem_size);
    if (!result.matched) return result;
    result = CompareField("mem_addr", dut.mem_addr, ref.mem_addr);
    if (!result.matched) return result;
    const uint32_t mask = MemoryDataMask(dut.mem_size);
    result = CompareField("mem_data", dut.mem_data & mask,
                          ref.mem_data & mask);
    if (!result.matched) return result;
  }

  result = CompareField("redirect_valid", dut.redirect_valid,
                        ref.redirect_valid);
  if (!result.matched) return result;
  if (dut.redirect_valid != 0) {
    result = CompareField("redirect_target_pc", dut.redirect_target_pc,
                          ref.redirect_target_pc);
    if (!result.matched) return result;
  }

  result = CompareField("mstatus", dut.csr.mstatus, ref.csr.mstatus);
  if (!result.matched) return result;
  result = CompareField("mtvec", dut.csr.mtvec, ref.csr.mtvec);
  if (!result.matched) return result;
  result = CompareField("mepc", dut.csr.mepc, ref.csr.mepc);
  if (!result.matched) return result;
  result = CompareField("mcause", dut.csr.mcause, ref.csr.mcause);
  if (!result.matched) return result;
  return CompareField("mtval", dut.csr.mtval, ref.csr.mtval);
}
