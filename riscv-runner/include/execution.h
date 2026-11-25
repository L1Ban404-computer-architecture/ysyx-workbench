#pragma once

#include <csignal>
#include <cstdint>
#include <optional>

#include "riscv_sim_api.h"

class LoadedModel;
class TraceOutputs;
struct DifftestFailure;

// runner 对一次运行的最终分类。
enum class TestStatus { kPass, kFail, kInterrupted };

// 在指令退休边界推进模型，完成差分检查、轨迹采集和退出判定。
class Executor {
public:
  // 借用模型、轨迹输出和 monitor 设置的中断标志。ref 为空时仅运行 DUT。
  Executor(LoadedModel &dut, LoadedModel *ref, TraceOutputs &trace_outputs,
           const volatile std::sig_atomic_t &interrupt_flag);

  // 最多推进一条退休指令。已结束时直接返回。
  void Step();

  // 连续单步直到结束。
  void Run();

  // 借用最近的 DUT 退休记录，下一次退休时覆盖。尚无记录时为空。
  const std::optional<rv_sim_retire_trace_t> &last_retire() const {
    return last_retire_;
  }

  // 最终结果已发布时返回 true。
  bool finished() const { return result_.has_value(); }
  // 在执行结束后读取最终结果。
  TestStatus result() const { return result_.value(); }

  // 返回供 SDB 展示的状态名。
  const char *state_name() const;

  bool interrupt_requested() const { return interrupt_flag_ != 0; }

  // 在指令边界请求结束。
  void RequestQuit(const char *reason = "interrupted by user");

private:
  void Finish(TestStatus status, const char *reason,
              const DifftestFailure *reference_failure = nullptr);

  LoadedModel &dut_;
  LoadedModel *ref_;
  TraceOutputs &trace_outputs_;
  const volatile std::sig_atomic_t &interrupt_flag_;
  std::optional<rv_sim_retire_trace_t> last_retire_;
  std::optional<TestStatus> result_;
  uint32_t a0_ = 0;
};
