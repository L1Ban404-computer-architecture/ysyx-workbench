#include "runner.h"

#include <cerrno>
#include <string>

#include "address_trace.h"
#include "difftest.h"
#include "inst_trace.h"
#include "interrupt.h"
#include "loaded_model.h"
#include "logger.h"
#include "retire_validation.h"
#include "result_report.h"
#include "trace.h"

namespace {

constexpr uint32_t kEbreak = 0x00100073u;
constexpr uint8_t kA0Register = 10;

void LogModelCallFailure(const LoadedModel &model, const char *operation,
                         int rc) {
  RunnerLog(true, "%s: %s failed: rc=%d\n", model.path().c_str(), operation,
            rc);
}

}  // namespace

Executor::Executor(LoadedModel &dut, LoadedModel *ref, TraceManager *trace,
                   AddressTraceWriter *mtrace, InstTraceWriter *insttrace)
    : dut_(dut), ref_(ref), trace_(trace), mtrace_(mtrace),
      insttrace_(insttrace), result_status_(TestStatus::kFail) {}

int Executor::Step() {
  if (finished()) return ExitCodeForStatus(result_status_);
  // 信号处理器只置位，模型的退出由指令边界处理。
  if (InterruptRequested()) {
    return RequestQuit();
  }

  rv_sim_retire_trace_t dut_trace = {};
  const int dut_rc = dut_.ExecuteInstruction(&dut_trace);
  if (dut_rc == ECANCELED) {
    return RequestQuit("DUT requested quit");
  }
  if (dut_rc != 0) {
    LogModelCallFailure(dut_, "rv_sim_execute_instruction", dut_rc);
    return ReportResult(TestStatus::kFail, "DUT execution error", last_trace());
  }

  std::string validation_error;
  if (!ValidateRetireTrace(dut_trace, &validation_error, dut_.info().gpr_count)) {
    return ReportResult(TestStatus::kFail, "invalid DUT retire trace",
                        &dut_trace, validation_error.c_str());
  }

  state_ = State::kRunning;
  last_trace_ = dut_trace;
  has_last_trace_ = true;
  if (dut_trace.gpr_we != 0 && dut_trace.gpr_waddr == kA0Register) {
    a0_ = dut_trace.gpr_wdata;
  }

  const int ref_rc = SyncReference(dut_trace);
  if (ref_rc != 0) return ref_rc;

  if (mtrace_ != nullptr && dut_trace.mem_op != RV_SIM_MEM_NONE &&
      !mtrace_->Write(dut_trace.mem_addr)) {
    return ReportResult(TestStatus::kFail, "mtrace write error", &dut_trace);
  }
  if (insttrace_ != nullptr && !insttrace_->Write(dut_trace, dut_)) {
    return ReportResult(TestStatus::kFail, "insttrace error", &dut_trace);
  }

  if (trace_ != nullptr) {
    trace_->OnInstruction(dut_trace);
  }

  // AM 以 EBREAK 结束，a0 保存程序退出码。
  if (dut_trace.instr == kEbreak) {
    if (a0_ == 0) {
      return ReportResult(TestStatus::kPass, "program ended with a0=0",
                          &dut_trace);
    }
    return ReportResult(TestStatus::kFail, "program aborted with nonzero a0",
                        &dut_trace);
  }

  // Ctrl-C 若发生在本条指令执行期间，DUT/reference 已完成同一退休边界，
  // 再由 runner 统一结束，避免留下半同步模型状态。
  if (InterruptRequested()) {
    return RequestQuit();
  }
  return 0;
}

int Executor::Run() {
  while (!finished()) {
    const int rc = Step();
    if (rc != 0) return rc;
  }
  return ExitCodeForStatus(result_status_);
}

const rv_sim_retire_trace_t *Executor::last_trace() const {
  return has_last_trace_ ? &last_trace_ : nullptr;
}

bool Executor::finished() const { return state_ == State::kFinished; }

const char *Executor::state_name() const {
  switch (state_) {
    case State::kReady: return "READY";
    case State::kRunning: return "RUNNING";
    case State::kFinished: return "FINISHED";
  }
  return "UNKNOWN";
}

int Executor::RequestQuit(const char *reason) {
  return ReportResult(TestStatus::kInterrupted, reason, last_trace());
}

int Executor::SyncReference(const rv_sim_retire_trace_t &dut_trace) {
  if (ref_ == nullptr) return 0;

  if (dut_trace.skip_difftest != 0) {
    // MMIO 等操作的结果可能随宿主变化。将 DUT 的行为直接同步给参考模型。
    const int rc = ref_->ExecuteBehavior(&dut_trace);
    if (rc == 0) return 0;
    LogModelCallFailure(*ref_, "rv_sim_execute_behavior", rc);
    return ReportReferenceFailure(
        "reference behavior error", dut_trace, nullptr,
        "rv_sim_execute_behavior has no retire trace output");
  }

  rv_sim_retire_trace_t ref_trace = {};
  const int rc = ref_->ExecuteInstruction(&ref_trace);
  if (rc != 0) {
    LogModelCallFailure(*ref_, "rv_sim_execute_instruction", rc);
    return ReportReferenceFailure(
        "reference execution error", dut_trace, nullptr,
        "rv_sim_execute_instruction failed before producing a trace");
  }
  std::string validation_error;
  if (!ValidateRetireTrace(ref_trace, &validation_error, ref_->info().gpr_count)) {
    return ReportReferenceFailure("invalid reference retire trace", dut_trace,
                                  &ref_trace, validation_error.c_str());
  }
  const TraceCompareResult comparison = CompareTrace(dut_trace, ref_trace);
  if (!comparison.matched) {
    return ReportReferenceFailure("difftest mismatch", dut_trace, &ref_trace,
                                  nullptr, &comparison.mismatch);
  }
  return 0;
}

int Executor::FinalizeResult(TestResultReport report) {
  if (finished()) return ExitCodeForStatus(result_status_);
  // 指令轨迹必须先落盘，关闭失败也计入最终结果。
  std::string final_reason = report.reason;
  if (insttrace_ != nullptr && !insttrace_->Close()) {
    report.status = TestStatus::kFail;
    final_reason += "; insttrace close error";
  }
  report.reason = final_reason.c_str();
  LogTestResult(report);
  result_status_ = report.status;
  state_ = State::kFinished;
  return ExitCodeForStatus(result_status_);
}

int Executor::ReportResult(TestStatus status, const char *reason,
                           const rv_sim_retire_trace_t *trace,
                           const char *trace_diagnostic) {
  TestResultReport report;
  report.status = status;
  report.reason = reason;
  report.dut = {dut_.path().c_str(), trace, trace_diagnostic};
  return FinalizeResult(report);
}

int Executor::ReportReferenceFailure(
    const char *reason, const rv_sim_retire_trace_t &dut_trace,
    const rv_sim_retire_trace_t *ref_trace, const char *ref_diagnostic,
    const DifftestMismatch *mismatch) {
  const ModelRetireReport ref_report = {
      ref_ != nullptr ? ref_->path().c_str() : "unknown",
      ref_trace,
      ref_diagnostic,
  };
  TestResultReport report;
  report.status = TestStatus::kFail;
  report.reason = reason;
  report.dut = {dut_.path().c_str(), &dut_trace, nullptr};
  report.ref = &ref_report;
  report.mismatch = mismatch;
  return FinalizeResult(report);
}
