#pragma once

#include <optional>

#include "difftest.h"
#include "execution.h"

// 一个模型参与最终诊断的退休信息。
struct ModelRetireReport {
  const char *model_path = "unknown";
  std::optional<rv_sim_retire_trace_t> retire = std::nullopt;
  // 说明模型为何没有产生退休记录。
  const char *diagnostic = nullptr;
};

// 最终状态及 DUT、REF 与差分诊断。引用的数据需保留至日志输出结束。
struct TestResultReport {
  TestStatus status = TestStatus::kFail;
  const char *reason = "unknown";
  ModelRetireReport dut = {};
  std::optional<ModelRetireReport> ref = std::nullopt;
  std::optional<DifftestMismatch> mismatch = std::nullopt;
};

// 将结果摘要同时写入 runner 日志和终端。
void LogTestResult(const TestResultReport &report);
