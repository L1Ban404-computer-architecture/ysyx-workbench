#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "riscv_sim_api.h"

class DebugAccess;

// 选择每条指令的退休 PC，或匹配指定 GPR 的写回。
struct TraceRegisterTarget {
  enum class Kind { kPc, kGpr };

  std::string name;
  Kind kind = Kind::kGpr;
  uint32_t index = 0;
};

// 用于匹配退休访存的半开区间 [begin, end)。
struct TraceMemoryTarget {
  uint32_t begin = 0;
  uint32_t end = 1;
};

// 配置文本、二进制及退休历史轨迹。
struct TraceOptions {
  static constexpr std::size_t kDefaultRetireTraceDepth = 1024;

  bool enable_mtrace = false;
  bool enable_insttrace = false;
  std::vector<TraceRegisterTarget> regs;
  std::vector<TraceMemoryTarget> mems;
  std::string retire_trace_path;
  std::size_t retire_trace_depth = kDefaultRetireTraceDepth;
};

// 管理一次运行的退休轨迹输出，文件随对象释放。
class TraceOutputs {
public:
  TraceOutputs(const std::string &log_dir, const TraceOptions &options,
               const rv_sim_model_info_t &info);

  // 在差分检查前保存有效的 DUT 退休记录。
  void RecordRetirement(const rv_sim_retire_trace_t &retire);

  // 退出时将已保留的记录按退休顺序写出，I/O 失败时返回 false。
  bool DumpRetireTrace() const;

  // 依次从一条退休记录写出已启用的内存地址、指令和文本轨迹。
  // 分支分类所需的调试读取失败时返回 false。
  bool WriteRetirement(const rv_sim_retire_trace_t &retire, DebugAccess &dut);

private:
  using File = std::unique_ptr<std::FILE, int (*)(std::FILE *)>;

  void OpenTextTrace(const std::string &path);
  void OpenInstructionTrace(const std::string &path,
                            const rv_sim_model_info_t &info);
  void WriteMemoryAddressTrace(uint32_t address);
  bool WriteInstructionTrace(const rv_sim_retire_trace_t &retire,
                             DebugAccess &dut);
  void WriteTextTrace(const rv_sim_retire_trace_t &retire);

  TraceOptions options_;
  uint32_t gpr_count_;
  File text_trace_{nullptr, std::fclose};
  File mtrace_{nullptr, std::fclose};
  File insttrace_{nullptr, std::fclose};
  std::vector<rv_sim_retire_trace_t> retire_trace_;
  std::size_t oldest_retire_ = 0;
};
