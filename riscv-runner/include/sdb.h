#pragma once

#include <cstdint>
#include <string>

#include "watchpoint.h"

class Executor;
class LoadedModel;

/** @brief 简单调试器上下文，负责交互式命令解析和单步/查看状态。 */
class SdbContext {
 public:
  SdbContext(LoadedModel &dut, Executor &executor);

  /** @brief 进入 SDB 交互式主循环。 */
  int MainLoop();

 private:
  int Continue();
  int StepN(uint64_t n);
  void PrintRegisters();
  void PrintState();
  void PrintMemory(uint64_t addr, uint64_t count);
  void AddWatchpoint(const std::string &expression);
  void PrintWatchpoints() const;
  void DeleteWatchpoint(uint64_t id);
  bool CheckWatchpoints();
  void PrintHelp() const;

  LoadedModel &dut_;
  Executor &executor_;
  WatchpointManager watchpoints_;
};
