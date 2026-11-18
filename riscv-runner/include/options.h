#pragma once

#include <cstdint>
#include <string>
#include <vector>

/** @brief 已解析的寄存器 trace 目标。 */
struct TraceRegisterTarget {
  enum class Kind { kPc, kGpr };

  std::string name;
  Kind kind = Kind::kGpr;
  uint32_t index = 0;
};

/** @brief RV32 地址空间内的半开内存 trace 区间。 */
struct TraceMemoryTarget {
  uint32_t begin = 0;
  uint32_t end = 1;
};

/** @brief 运行器命令行参数解析后的统一配置。 */
struct RunOptions {
  std::string dut_path;
  std::string image_path;
  std::string ref_path;
  std::string log_dir = "logs";
  bool enable_mtrace = false;
  bool enable_insttrace = false;
  bool enable_sdb = false;
  std::vector<TraceRegisterTarget> trace_regs;
  std::vector<TraceMemoryTarget> trace_mems;

  /** @brief 是否启用 DUT 与 reference 的退休轨迹差分比较。 */
  bool difftest_enabled() const { return !ref_path.empty(); }

  /** @brief 是否启用寄存器或内存变化 trace。 */
  bool trace_enabled() const {
    return !trace_regs.empty() || !trace_mems.empty();
  }
};

/** @brief 命令行解析结果。 */
enum class ParseStatus {
  kOk,    /**< 参数有效，可以继续运行。 */
  kHelp,  /**< 用户请求帮助信息。 */
  kError, /**< 参数错误，需要打印用法并退出。 */
};

/** @brief 解析命令行参数并写入 out。 */
ParseStatus ParseOptions(int argc, char **argv, RunOptions *out);

/** @brief 打印命令行用法。 */
void PrintUsage(const char *prog);
