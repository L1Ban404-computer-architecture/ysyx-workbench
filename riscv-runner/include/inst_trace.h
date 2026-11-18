#pragma once

#include <cstdio>
#include <string>

#include "riscv_sim_api.h"

class DebugAccess;

/** @brief 将每条退休指令写成带平台信息的二进制取指评估轨迹。 */
class InstTraceWriter {
 public:
  InstTraceWriter() = default;
  InstTraceWriter(const InstTraceWriter &) = delete;
  InstTraceWriter &operator=(const InstTraceWriter &) = delete;
  ~InstTraceWriter();

  bool Open(const std::string &path, const rv_sim_model_info_t &info);
  /** @brief 分类并写出退休指令；分支目标为 PC+4 时按需读取源 GPR。 */
  bool Write(const rv_sim_retire_trace_t &trace, DebugAccess &dut);
  /** @brief 刷新并关闭文件；须在打印最终运行结果前检查返回值。 */
  bool Close();

 private:
  std::FILE *file_ = nullptr;
  std::string path_;
  uint32_t gpr_count_ = 0;
};
