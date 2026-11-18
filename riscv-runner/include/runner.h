#pragma once

#include <cstdint>

#include "riscv_sim_api.h"

class LoadedModel;
class AddressTraceWriter;
class InstTraceWriter;
class TraceManager;
struct DifftestMismatch;
struct TestResultReport;
enum class TestStatus;

/** @brief 驱动 DUT 执行，并在需要时同步 reference、写出 trace。 */
class Executor {
 public:
  Executor(LoadedModel &dut, LoadedModel *ref, TraceManager *trace,
           AddressTraceWriter *mtrace = nullptr,
           InstTraceWriter *insttrace = nullptr);

  /** @brief 执行一条 DUT 指令，并完成 DiffTest/Trace/状态处理。 */
  int Step();

  /** @brief 持续执行，直到 DUT 进入非运行态或出现错误。 */
  int Run();

  /** @brief 最近一条退休 trace；尚未退休时返回 nullptr。 */
  const rv_sim_retire_trace_t *last_trace() const;

  /** @brief runner 是否已经产生最终结果。 */
  bool finished() const;

  /** @brief 返回 runner 私有生命周期的可读名称。 */
  const char *state_name() const;

  /** @brief 在安全的指令边界结束 runner，并返回用户退出码。 */
  int RequestQuit(const char *reason = "interrupted by user");

 private:
  int SyncReference(const rv_sim_retire_trace_t &dut_trace);
  void FinalizeResult(TestResultReport report);
  void ReportResult(TestStatus status, const char *reason,
                    const rv_sim_retire_trace_t *trace,
                    const char *trace_diagnostic = nullptr);
  int ReportReferenceFailure(const char *reason,
                             const rv_sim_retire_trace_t &dut_trace,
                             const rv_sim_retire_trace_t *ref_trace,
                             const char *ref_diagnostic,
                             const DifftestMismatch *mismatch = nullptr);

  LoadedModel &dut_;
  LoadedModel *ref_ = nullptr;
  TraceManager *trace_ = nullptr;
  AddressTraceWriter *mtrace_ = nullptr;
  InstTraceWriter *insttrace_ = nullptr;
  enum class State { kReady, kRunning, kFinished };
  State state_ = State::kReady;
  rv_sim_retire_trace_t last_trace_ = {};
  uint32_t a0_ = 0;
  bool has_last_trace_ = false;
  TestStatus result_status_;
};
