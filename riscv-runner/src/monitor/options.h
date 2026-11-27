#pragma once

#include <string>

#include "trace.h"

// 运行器命令行参数解析后的统一配置。
struct RunOptions {
  std::string dut_path;
  std::string image_path;
  std::string ref_path; // 为空时只运行 DUT
  std::string log_dir = "logs";
  bool enable_sdb = false;
  TraceOptions trace;
};

// 命令行解析结果。
enum class ParseStatus {
  kOk,    // 参数有效，可以继续运行。
  kHelp,  // 用户请求帮助信息。
  kError, // 参数错误，需要打印用法并退出。
};

// 将命令行参数写入默认初始化的 out。仅在返回 kOk 时使用解析结果。
ParseStatus ParseOptions(int argc, char **argv, RunOptions *out);

// 打印命令行用法。
void PrintUsage(const char *prog);
