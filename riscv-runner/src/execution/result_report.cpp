#include "result_report.h"

#include <cinttypes>

#include "logger.h"
#include "model.h"

namespace {

const char *TestStatusName(TestStatus status) {
  switch (status) {
  case TestStatus::kPass:
    return "PASS";
  case TestStatus::kFail:
    return "FAIL";
  case TestStatus::kInterrupted:
    return "INTERRUPTED";
  }
  return "UNKNOWN";
}

void LogModelRetireReport(const char *role, const ModelRetireReport &report) {
  RunnerLog(true, "  %s model:  %s\n", role, report.model_path);
  if (!report.retire) {
    RunnerLog(true, "  %s retire: unavailable", role);
    if (report.diagnostic != nullptr) {
      RunnerLog(true, " (%s)", report.diagnostic);
    }
    RunnerLog(true, "\n");
    return;
  }

  RunnerLog(true, "  %s retire:\n", role);
  const rv_sim_retire_trace_t &retire = report.retire.value();
  RunnerLog(true, "    instid:      %" PRIu64 "\n", retire.instid);
  RunnerLog(true, "    instruction: pc=0x%08" PRIx32 " instr=0x%08" PRIx32 "\n",
            retire.pc, retire.instr);

  RunnerLog(true, "    difftest:    %s\n",
            retire.skip_difftest != 0 ? "skipped" : "enabled");

  if (retire.gpr_we != 0) {
    RunnerLog(true, "    gpr write:   x%u <- 0x%08" PRIx32 "\n",
              static_cast<unsigned>(retire.gpr_waddr), retire.gpr_wdata);
  } else {
    RunnerLog(true, "    gpr write:   none\n");
  }

  if (retire.mem_op != RV_SIM_MEM_NONE) {
    const bool is_write = retire.mem_op == RV_SIM_MEM_WRITE;
    RunnerLog(
        true,
        "    memory:      %s size=%u addr=0x%08" PRIx32 " %s 0x%08" PRIx32 "\n",
        is_write ? "write" : "read", static_cast<unsigned>(retire.mem_size),
        retire.mem_addr, is_write ? "<-" : "->",
        retire.mem_data & RetireMemoryDataMask(retire.mem_size));
  } else {
    RunnerLog(true, "    memory:      none\n");
  }

  if (retire.redirect_valid != 0) {
    RunnerLog(true, "    next pc:     0x%08" PRIx32 " (redirect)\n",
              retire.redirect_target_pc);
  } else {
    RunnerLog(true, "    next pc:     none\n");
  }

  RunnerLog(true,
            "    csr:         mstatus=0x%08" PRIx32 " mtvec=0x%08" PRIx32
            " mepc=0x%08" PRIx32 " mcause=0x%08" PRIx32 " mtval=0x%08" PRIx32
            "\n",
            retire.csr.mstatus, retire.csr.mtvec, retire.csr.mepc,
            retire.csr.mcause, retire.csr.mtval);
}

} // namespace

void LogTestResult(const TestResultReport &report) {
  // 与客户程序可能正在原地刷新的串口状态行分隔开，避免 Ctrl-C 摘要粘连。
  RunnerLog(true, "\ntest result: %s\n", TestStatusName(report.status));
  RunnerLog(true, "  summary:\n");
  RunnerLog(true, "    reason:  %s\n", report.reason);
  if (report.mismatch) {
    const auto &mismatch = report.mismatch.value();
    RunnerLog(true, "    mismatch: %s dut=0x%" PRIx64 " ref=0x%" PRIx64 "\n",
              mismatch.field, mismatch.dut_value, mismatch.ref_value);
  }

  LogModelRetireReport("dut", report.dut);
  if (report.ref)
    LogModelRetireReport("ref", report.ref.value());
}
