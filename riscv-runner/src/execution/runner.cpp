#include "execution.h"

#include <cerrno>

#include "difftest.h"
#include "logger.h"
#include "model.h"
#include "result_report.h"
#include "trace.h"

namespace {

constexpr uint32_t kEbreak = 0x00100073u;
constexpr uint32_t kA0Register = 10;

} // namespace

Executor::Executor(LoadedModel &dut, LoadedModel *ref,
                   TraceOutputs &trace_outputs,
                   const volatile std::sig_atomic_t &interrupt_flag)
    : dut_(dut), ref_(ref), trace_outputs_(trace_outputs),
      interrupt_flag_(interrupt_flag) {}

void Executor::Step() {
  if (finished())
    return;
  // 在推进 DUT 前响应已经到达的中断请求。
  if (interrupt_requested())
    return RequestQuit();

  rv_sim_retire_trace_t dut_retire = {};
  const int dut_rc = dut_.ExecuteInstruction(&dut_retire);
  if (dut_rc == ECANCELED)
    return RequestQuit("DUT requested quit");
  if (dut_rc != 0) {
    // 本次调用失败时输出无效，报告上一次退休。
    RunnerLog(true, "%s: rv_sim_execute_instruction failed: rc=%d\n",
              dut_.path().c_str(), dut_rc);
    return Finish(TestStatus::kFail, "DUT execution error");
  }

  last_retire_ = dut_retire;
  trace_outputs_.RecordRetirement(dut_retire);

  if (ref_ != nullptr) {
    if (const auto failure = CheckReference(*ref_, dut_retire)) {
      return Finish(TestStatus::kFail, failure->reason, &failure.value());
    }
  }

  // 启用差分时，先完成比较或同步，再把本条退休记录写入轨迹。
  if (!trace_outputs_.WriteRetirement(dut_retire, dut_))
    return Finish(TestStatus::kFail, "insttrace error");

  // 按 AM 的约定，EBREAK 结束程序，a0 为 0 表示通过。
  if (dut_retire.instr == kEbreak) {
    uint64_t a0 = 0;
    const int rc = dut_.ReadRegister(RV_SIM_REG_GPR, kA0Register, &a0);
    if (rc != 0) {
      RunnerLog(true, "%s: rv_sim_read_register failed for a0: rc=%d\n",
                dut_.path().c_str(), rc);
      return Finish(TestStatus::kFail, "DUT register read error");
    }
    if (a0 == 0)
      return Finish(TestStatus::kPass, "program ended with a0=0");
    return Finish(TestStatus::kFail, "program aborted with nonzero a0");
  }

  // 执行期间收到的中断延迟到 DUT 和 REF 完成同一退休边界后处理。
  if (interrupt_requested())
    RequestQuit();
}

void Executor::Run() {
  while (!finished())
    Step();
}

const char *Executor::state_name() const {
  if (finished())
    return "FINISHED";
  return last_retire_ ? "RUNNING" : "READY";
}

void Executor::RequestQuit(const char *reason) {
  Finish(TestStatus::kInterrupted, reason);
}

void Executor::Finish(TestStatus status, const char *reason,
                      const DifftestFailure *reference_failure) {
  if (finished())
    return;

  TestResultReport report{status, reason, {dut_.path().c_str(), last_retire()}};
  if (reference_failure != nullptr) {
    report.ref = ModelRetireReport{ref_->path().c_str(),
                                   reference_failure->ref_retire,
                                   reference_failure->diagnostic};
    report.mismatch = reference_failure->mismatch;
  }
  LogTestResult(report);
  result_ = status;
}
