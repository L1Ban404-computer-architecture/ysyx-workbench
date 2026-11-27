#include "difftest.h"

#include "logger.h"
#include "model.h"

namespace {

template <typename T>
std::optional<DifftestMismatch> CompareField(const char *name, T dut, T ref) {
  if (dut == ref)
    return std::nullopt;
  return DifftestMismatch{name, static_cast<uint64_t>(dut),
                          static_cast<uint64_t>(ref)};
}

// 比较架构可见字段，按固定顺序返回首个差异。
std::optional<DifftestMismatch>
CompareRetireRecords(const rv_sim_retire_trace_t &dut,
                     const rv_sim_retire_trace_t &ref) {
  auto mismatch = CompareField("pc", dut.pc, ref.pc);
  if (mismatch)
    return mismatch;
  mismatch = CompareField("instr", dut.instr, ref.instr);
  if (mismatch)
    return mismatch;

  mismatch = CompareField("gpr_we", dut.gpr_we, ref.gpr_we);
  if (mismatch)
    return mismatch;
  if (dut.gpr_we != 0) {
    mismatch = CompareField("gpr_waddr", dut.gpr_waddr, ref.gpr_waddr);
    if (mismatch)
      return mismatch;
    mismatch = CompareField("gpr_wdata", dut.gpr_wdata, ref.gpr_wdata);
    if (mismatch)
      return mismatch;
  }

  mismatch = CompareField("mem_op", dut.mem_op, ref.mem_op);
  if (mismatch)
    return mismatch;
  if (dut.mem_op != RV_SIM_MEM_NONE) {
    mismatch = CompareField("mem_size", dut.mem_size, ref.mem_size);
    if (mismatch)
      return mismatch;
    mismatch = CompareField("mem_addr", dut.mem_addr, ref.mem_addr);
    if (mismatch)
      return mismatch;
    // 访存数据仅比较访问宽度覆盖的低位字节。
    const uint32_t mask = RetireMemoryDataMask(dut.mem_size);
    mismatch =
        CompareField("mem_data", dut.mem_data & mask, ref.mem_data & mask);
    if (mismatch)
      return mismatch;
  }

  mismatch =
      CompareField("redirect_valid", dut.redirect_valid, ref.redirect_valid);
  if (mismatch)
    return mismatch;
  if (dut.redirect_valid != 0) {
    mismatch = CompareField("redirect_target_pc", dut.redirect_target_pc,
                            ref.redirect_target_pc);
    if (mismatch)
      return mismatch;
  }

  mismatch = CompareField("mstatus", dut.csr.mstatus, ref.csr.mstatus);
  if (mismatch)
    return mismatch;
  mismatch = CompareField("mtvec", dut.csr.mtvec, ref.csr.mtvec);
  if (mismatch)
    return mismatch;
  mismatch = CompareField("mepc", dut.csr.mepc, ref.csr.mepc);
  if (mismatch)
    return mismatch;
  mismatch = CompareField("mcause", dut.csr.mcause, ref.csr.mcause);
  if (mismatch)
    return mismatch;
  return CompareField("mtval", dut.csr.mtval, ref.csr.mtval);
}

} // namespace

std::optional<DifftestFailure>
CheckReference(LoadedModel &ref, const rv_sim_retire_trace_t &dut_retire) {
  if (dut_retire.skip_difftest != 0) {
    // MMIO 等操作的结果可能随宿主变化，直接将 DUT 的行为同步给参考模型。
    const int rc = ref.ExecuteBehavior(&dut_retire);
    if (rc == 0)
      return std::nullopt;
    RunnerLog(true, "%s: rv_sim_execute_behavior failed: rc=%d\n",
              ref.path().c_str(), rc);
    return DifftestFailure{"reference behavior error",
                           "rv_sim_execute_behavior has no retire trace output",
                           {},
                           {}};
  }

  rv_sim_retire_trace_t ref_retire = {};
  const int rc = ref.ExecuteInstruction(&ref_retire);
  if (rc != 0) {
    RunnerLog(true, "%s: rv_sim_execute_instruction failed: rc=%d\n",
              ref.path().c_str(), rc);
    return DifftestFailure{
        "reference execution error",
        "rv_sim_execute_instruction failed before producing a trace",
        {},
        {}};
  }
  if (const auto mismatch = CompareRetireRecords(dut_retire, ref_retire))
    return DifftestFailure{"difftest mismatch", nullptr, ref_retire, mismatch};
  return std::nullopt;
}
