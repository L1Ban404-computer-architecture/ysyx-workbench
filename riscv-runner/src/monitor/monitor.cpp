#include "monitor.h"

#include <csignal>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <new>
#include <optional>
#include <string>
#include <vector>

#include "debugger.h"
#include "execution.h"
#include "logger.h"
#include "model.h"
#include "options.h"
#include "trace.h"

namespace {

volatile std::sig_atomic_t g_interrupt_requested = 0;

void InstallInterruptHandler() {
  struct sigaction action = {};
  action.sa_handler = [](int) { g_interrupt_requested = 1; };
  sigemptyset(&action.sa_mask);
  // sa_flags 为 0，Ctrl-C 可以打断 SDB 的阻塞输入。
  sigaction(SIGINT, &action, nullptr);
}

// 以原始字节读取镜像，加载地址由模型的 ABI 实现决定。
std::vector<uint8_t> ReadImage(const std::string &path) {
  std::ifstream file(path, std::ios::binary);
  return {std::istreambuf_iterator<char>(file),
          std::istreambuf_iterator<char>()};
}

std::string ModelBaseName(const std::string &path) {
  std::string name = std::filesystem::path(path).filename().string();
  if (name.rfind("lib", 0) == 0)
    name.erase(0, 3);
  constexpr const char *kSoSuffix = ".so";
  if (name.size() > 3 && name.compare(name.size() - 3, 3, kSoSuffix) == 0) {
    name.resize(name.size() - 3);
  }
  return name.empty() ? "model" : name;
}

std::string MakeModelOutputPathPrefix(const std::string &log_dir,
                                      const char *role,
                                      const std::string &model_path) {
  // 即使 DUT 和 REF 来自同名动态库，也使用各自的输出路径前缀。
  const std::string stem = std::string(role) + "-" + ModelBaseName(model_path);
  return (std::filesystem::path(log_dir) / stem).string();
}

// 模型和轨迹在此函数退出时释放，释放期间 runner 日志仍可用。
TestStatus RunSimulation(const RunOptions &options) {
  const auto image = ReadImage(options.image_path);

  LoadedModel dut;
  dut.Open(options.dut_path.c_str());
  const std::string dut_output_prefix =
      MakeModelOutputPathPrefix(options.log_dir, "dut", options.dut_path);
  rv_sim_runtime_config_t dut_config = {};
  dut_config.role = RV_SIM_ROLE_DUT;
  dut_config.output_path_prefix = dut_output_prefix.c_str();

  std::optional<LoadedModel> ref;
  std::string ref_output_prefix;
  rv_sim_runtime_config_t ref_config = {};
  if (!options.ref_path.empty()) {
    ref.emplace().Open(options.ref_path.c_str());
    ref_output_prefix =
        MakeModelOutputPathPrefix(options.log_dir, "ref", options.ref_path);
    ref_config.role = RV_SIM_ROLE_REF;
    ref_config.output_path_prefix = ref_output_prefix.c_str();
  }

  std::optional<TraceOutputs> trace_outputs;
  try {
    trace_outputs.emplace(options.log_dir, options.trace, dut.info());
  } catch (const std::bad_alloc &error) {
    RunnerLog(true, "cannot initialize trace outputs: %s\n", error.what());
    return TestStatus::kFail;
  }
  dut.Instantiate(dut_config, image);
  if (ref)
    ref->Instantiate(ref_config, image);

  // 模型初始化可能覆盖 SIGINT 处理器。就绪后恢复 runner 的处理器，
  // 由执行器在安全的指令边界报告中断。
  InstallInterruptHandler();

  Executor executor(dut, ref ? &ref.value() : nullptr, *trace_outputs,
                    g_interrupt_requested);
  if (options.enable_sdb) {
    RunDebugger(dut, dut.info().gpr_count, executor);
  } else {
    executor.Run();
  }
  const TestStatus result = executor.result();
  if (!trace_outputs->DumpRetireTrace() && result == TestStatus::kPass)
    return TestStatus::kFail;
  return result;
}

int ExitCodeForStatus(TestStatus status) {
  switch (status) {
  case TestStatus::kPass:
    return 0;
  case TestStatus::kFail:
    return 1;
  case TestStatus::kInterrupted:
    return 130;
  }
  return 1;
}

} // namespace

int RunMonitor(int argc, char **argv) {
  g_interrupt_requested = 0;
  InstallInterruptHandler();

  RunOptions options;
  const ParseStatus status = ParseOptions(argc, argv, &options);
  if (status != ParseStatus::kOk) {
    PrintUsage(argv[0]);
    return status == ParseStatus::kHelp ? 0 : 2;
  }
  std::filesystem::create_directories(options.log_dir);
  const std::string runner_log_path =
      (std::filesystem::path(options.log_dir) / "runner.log").string();
  RunnerLogOpen(runner_log_path.c_str());
  RunnerLog(false, "runner log dir: %s\n", options.log_dir.c_str());

  const TestStatus result = RunSimulation(options);
  RunnerLogClose();
  return ExitCodeForStatus(result);
}
