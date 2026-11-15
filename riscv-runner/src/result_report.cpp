#include "result_report.h"

#include <cinttypes>
#include <cstring>

#include "logger.h"
#include "rv_contract.h"

namespace {

const char *TestStatusName(TestStatus status) {
  switch (status) {
    case TestStatus::kPass: return "PASS";
    case TestStatus::kFail: return "FAIL";
    case TestStatus::kInterrupted: return "INTERRUPTED";
  }
  return "UNKNOWN";
}

bool MemoryDataMask(uint8_t size, uint32_t *mask) {
  switch (size) {
    case 1: *mask = UINT8_MAX; return true;
    case 2: *mask = UINT16_MAX; return true;
    case 4: *mask = UINT32_MAX; return true;
    default: return false;
  }
}

void LogRetireTrace(const char *role, const ModelRetireReport &report) {
  RunnerLog(true, "  %s model:  %s\n", role, report.model_path);
  if (report.trace == nullptr) {
    RunnerLog(true, "  %s retire: unavailable", role);
    if (report.diagnostic != nullptr) {
      RunnerLog(true, " (%s)", report.diagnostic);
    }
    RunnerLog(true, "\n");
    return;
  }

  RunnerLog(true, "  %s retire:%s\n", role,
            report.diagnostic == nullptr ? "" : " invalid");
  if (report.diagnostic != nullptr) {
    RunnerLog(true, "    diagnostic:  %s\n", report.diagnostic);
  }

  const rv_sim_retire_trace_t &trace = *report.trace;
  RunnerLog(true, "    instid:      %" PRIu64 "\n", trace.instid);
  RunnerLog(true,
            "    instruction: pc=0x%08" PRIx32 " instr=0x%08" PRIx32 "\n",
            trace.pc, trace.instr);

  if (trace.skip_difftest == 0) {
    RunnerLog(true, "    difftest:    enabled\n");
  } else if (trace.skip_difftest == 1) {
    RunnerLog(true, "    difftest:    skipped\n");
  } else {
    RunnerLog(true, "    difftest:    invalid skip=%u\n",
              static_cast<unsigned>(trace.skip_difftest));
  }

  if (trace.gpr_we == 0) {
    RunnerLog(true, "    gpr write:   none\n");
  } else if (trace.gpr_we == 1 && trace.gpr_waddr < CONFIG_GPR_COUNT) {
    RunnerLog(true, "    gpr write:   x%u <- 0x%08" PRIx32 "\n",
              static_cast<unsigned>(trace.gpr_waddr), trace.gpr_wdata);
  } else if (trace.gpr_we == 1) {
    RunnerLog(true,
              "    gpr write:   invalid addr=x%u data=0x%08" PRIx32 "\n",
              static_cast<unsigned>(trace.gpr_waddr), trace.gpr_wdata);
  } else {
    RunnerLog(true,
              "    gpr write:   invalid enable=%u addr=x%u data=0x%08"
              PRIx32 "\n",
              static_cast<unsigned>(trace.gpr_we),
              static_cast<unsigned>(trace.gpr_waddr), trace.gpr_wdata);
  }

  uint32_t raw_mem_op = 0;
  static_assert(sizeof(raw_mem_op) == sizeof(trace.mem_op));
  std::memcpy(&raw_mem_op, &trace.mem_op, sizeof(raw_mem_op));
  if (raw_mem_op == RV_SIM_MEM_NONE) {
    RunnerLog(true, "    memory:      none\n");
  } else if (raw_mem_op == RV_SIM_MEM_READ ||
             raw_mem_op == RV_SIM_MEM_WRITE) {
    const bool is_write = raw_mem_op == RV_SIM_MEM_WRITE;
    uint32_t mask = 0;
    if (MemoryDataMask(trace.mem_size, &mask)) {
      RunnerLog(true,
                "    memory:      %s size=%u addr=0x%08" PRIx32
                " %s 0x%08" PRIx32 "\n",
                is_write ? "write" : "read",
                static_cast<unsigned>(trace.mem_size), trace.mem_addr,
                is_write ? "<-" : "->", trace.mem_data & mask);
    } else {
      RunnerLog(true,
                "    memory:      %s invalid size=%u addr=0x%08" PRIx32
                " raw-data=0x%08" PRIx32 "\n",
                is_write ? "write" : "read",
                static_cast<unsigned>(trace.mem_size), trace.mem_addr,
                trace.mem_data);
    }
  } else {
    RunnerLog(true,
              "    memory:      invalid op=%" PRIu32 " size=%u"
              " addr=0x%08" PRIx32 " raw-data=0x%08" PRIx32 "\n",
              raw_mem_op, static_cast<unsigned>(trace.mem_size),
              trace.mem_addr, trace.mem_data);
  }

  if (trace.redirect_valid == 0) {
    RunnerLog(true, "    next pc:     none\n");
  } else if (trace.redirect_valid == 1) {
    RunnerLog(true, "    next pc:     0x%08" PRIx32 " (redirect)\n",
              trace.redirect_target_pc);
  } else {
    RunnerLog(true,
              "    next pc:     invalid enable=%u target=0x%08" PRIx32
              "\n",
              static_cast<unsigned>(trace.redirect_valid),
              trace.redirect_target_pc);
  }

  RunnerLog(true,
            "    csr:         mstatus=0x%08" PRIx32 " mtvec=0x%08" PRIx32
            " mepc=0x%08" PRIx32 " mcause=0x%08" PRIx32
            " mtval=0x%08" PRIx32 "\n",
            trace.csr.mstatus, trace.csr.mtvec, trace.csr.mepc,
            trace.csr.mcause, trace.csr.mtval);
}

}  // namespace

int ExitCodeForStatus(TestStatus status) {
  switch (status) {
    case TestStatus::kPass: return 0;
    case TestStatus::kFail: return 1;
    case TestStatus::kInterrupted: return 130;
  }
  return 1;
}

void LogTestResult(const TestResultReport &report) {
  // 与客户程序可能正在原地刷新的串口状态行分隔开，避免 Ctrl-C 摘要粘连。
  RunnerLog(true, "\ntest result: %s\n", TestStatusName(report.status));
  RunnerLog(true, "  summary:\n");
  RunnerLog(true, "    reason:  %s\n", report.reason);
  if (report.mismatch != nullptr) {
    RunnerLog(true,
              "    mismatch: %s dut=0x%" PRIx64 " ref=0x%" PRIx64 "\n",
              report.mismatch->field, report.mismatch->dut_value,
              report.mismatch->ref_value);
  }

  LogRetireTrace("dut", report.dut);
  if (report.ref != nullptr) LogRetireTrace("ref", *report.ref);
}
