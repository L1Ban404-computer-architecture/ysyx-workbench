#pragma once

#include <cstdint>
#include <cstdio>
#include <vector>

#include "options.h"
#include "riscv_sim_api.h"

/** @brief 过滤退休事件中的寄存器和内存提交，并写入 trace 日志。 */
class TraceManager {
 public:
  TraceManager() = default;
  TraceManager(const TraceManager &) = delete;
  TraceManager &operator=(const TraceManager &) = delete;
  ~TraceManager();

  /** @brief 根据命令行配置初始化 trace 目标和日志文件。 */
  bool Initialize(const RunOptions &options);

  /** @brief 过滤退休事务，并用 model 提供的 instid 写出命中事件。 */
  void OnInstruction(const rv_sim_retire_trace_t &trace);

 private:
  FILE *log_ = nullptr;
  std::vector<TraceRegisterTarget> regs_;
  std::vector<TraceMemoryTarget> mems_;
};
