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

// 在退休边界驱动 DUT、同步参考模型，并发布跟踪记录和最终结果。
class Executor {
 public:
  Executor(LoadedModel &dut, LoadedModel *ref, TraceManager *trace,
           AddressTraceWriter *mtrace = nullptr,
           InstTraceWriter *insttrace = nullptr);

  // 执行并处理一条退休指令，返回 0 表示可以继续或已成功完成。
  int Step();

  // 批处理和调试器共用 Step，退出时返回最终结果对应的状态码。
  int Run();

  // 最近一条通过校验的退休记录。尚无记录时返回 nullptr。
  const rv_sim_retire_trace_t *last_trace() const;

  bool finished() const;
  const char *state_name() const;

  // 在安全的指令边界结束模拟，供 SIGINT 和 SDB 退出共用。
  int RequestQuit(const char *reason = "interrupted by user");

 private:
  int SyncReference(const rv_sim_retire_trace_t &dut_trace);
  int FinalizeResult(TestResultReport report);
  int ReportResult(TestStatus status, const char *reason,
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
