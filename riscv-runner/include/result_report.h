#pragma once

#include "difftest.h"
#include "riscv_sim_api.h"

/** @brief runner 对一次运行的最终分类。 */
enum class TestStatus {
  kPass,
  kFail,
  kInterrupted,
};

/** @brief 一个模型参与最终诊断的退休信息。 */
struct ModelRetireReport {
  const char *model_path = "unknown";
  const rv_sim_retire_trace_t *trace = nullptr;
  // trace 非空时表示该 trace 非法；为空时说明为何没有产生 trace。
  const char *diagnostic = nullptr;
};

/** @brief 最终结果、DUT 退休信息以及可选的 reference 诊断。 */
struct TestResultReport {
  TestStatus status = TestStatus::kFail;
  const char *reason = "unknown";
  ModelRetireReport dut = {};
  const ModelRetireReport *ref = nullptr;
  const DifftestMismatch *mismatch = nullptr;
};

/** @brief 将最终结果映射为稳定的 sim-runner 进程退出码。 */
int ExitCodeForStatus(TestStatus status);

/** @brief 将结果摘要同时写入 runner 日志和终端。 */
void LogTestResult(const TestResultReport &report);
