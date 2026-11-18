#include <cstdio>
#include <filesystem>
#include <fstream>
#include <vector>

#include "address_trace.h"
#include "inst_trace.h"
#include "interrupt.h"
#include "logger.h"
#include "loaded_model.h"
#include "options.h"
#include "runner.h"
#include "sdb.h"
#include "trace.h"

namespace {

bool ReadImage(const char *path, std::vector<uint8_t> *out) {
  std::ifstream file(path, std::ios::binary);
  if (!file) {
    RunnerLog(true, "cannot open image %s\n", path);
    return false;
  }

  file.seekg(0, std::ios::end);
  const std::streampos size = file.tellg();
  if (size < 0) {
    RunnerLog(true, "cannot determine image size %s\n", path);
    return false;
  }

  out->resize(static_cast<size_t>(size));
  file.seekg(0, std::ios::beg);
  if (!out->empty()) {
    file.read(reinterpret_cast<char *>(out->data()),
              static_cast<std::streamsize>(out->size()));
    if (!file) {
      RunnerLog(true, "cannot read image %s\n", path);
      return false;
    }
  }
  return true;
}

bool PrepareLogDir(const std::string &path) {
  namespace fs = std::filesystem;
  std::error_code ec;
  if (fs::exists(path, ec) && !fs::is_directory(path, ec)) {
    std::fprintf(stderr, "--log-dir points to a non-directory: %s\n",
                 path.c_str());
    return false;
  }
  if (!fs::create_directories(path, ec) && ec) {
    std::fprintf(stderr, "cannot create log dir %s: %s\n", path.c_str(),
                 ec.message().c_str());
    return false;
  }
  return true;
}

std::string ModelBaseName(const std::string &path) {
  std::string name = std::filesystem::path(path).filename().string();
  if (name.rfind("lib", 0) == 0) name.erase(0, 3);
  constexpr const char *kSoSuffix = ".so";
  if (name.size() > 3 &&
      name.compare(name.size() - 3, 3, kSoSuffix) == 0) {
    name.resize(name.size() - 3);
  }
  return name.empty() ? "model" : name;
}

std::string MakeModelOutputPathPrefix(const RunOptions &options,
                                      const char *role,
                                      const std::string &model_path) {
  const std::string stem = std::string(role) + "-" + ModelBaseName(model_path);
  return (std::filesystem::path(options.log_dir) / stem).string();
}

// 解析选项并准备模型，再进入批处理或 SDB。
int RunMonitor(int argc, char **argv) {
  ClearInterruptRequest();
  if (!InstallInterruptHandler()) {
    std::perror("cannot install SIGINT handler");
    return 1;
  }

  RunOptions options;
  const ParseStatus status = ParseOptions(argc, argv, &options);
  if (status == ParseStatus::kHelp) {
    PrintUsage(argv[0]);
    return 0;
  }
  if (status == ParseStatus::kError) {
    PrintUsage(argv[0]);
    return 2;
  }
  if (!PrepareLogDir(options.log_dir)) return 1;
  const std::string runner_log_path =
      (std::filesystem::path(options.log_dir) / "runner.log").string();
  if (!RunnerLogOpen(runner_log_path.c_str())) {
    return 1;
  }
  RunnerLog(false, "runner log dir: %s\n", options.log_dir.c_str());

  std::vector<uint8_t> image;
  if (!ReadImage(options.image_path.c_str(), &image)) return 1;

  TraceManager trace;
  TraceManager *trace_ptr = nullptr;
  if (options.trace_enabled()) {
    // trace 初始化不依赖模型；先完成文件准备，避免无效输出路径触发模型副作用。
    if (!trace.Initialize(options)) return 1;
    trace_ptr = &trace;
  }

  AddressTraceWriter mtrace;
  AddressTraceWriter *mtrace_ptr = nullptr;
  if (options.enable_mtrace) {
    const std::string path =
        (std::filesystem::path(options.log_dir) / "runner-mtrace.bin").string();
    if (!mtrace.Open(path, "mtrace")) return 1;
    mtrace_ptr = &mtrace;
  }

  InstTraceWriter insttrace;
  InstTraceWriter *insttrace_ptr = nullptr;

  LoadedModel dut;
  if (!dut.Open(options.dut_path.c_str())) return 1;
  const std::string dut_output_prefix =
      MakeModelOutputPathPrefix(options, "dut", options.dut_path);
  rv_sim_runtime_config_t dut_config = {};
  dut_config.role = RV_SIM_ROLE_DUT;
  dut_config.output_path_prefix = dut_output_prefix.c_str();

  LoadedModel ref;
  LoadedModel *ref_ptr = nullptr;
  std::string ref_output_prefix;
  rv_sim_runtime_config_t ref_config = {};
  if (options.difftest_enabled()) {
    // reference 是可选模型；未指定 --ref 时 runner 只驱动 DUT 连续执行。
    if (!ref.Open(options.ref_path.c_str())) return 1;
    ref_output_prefix =
        MakeModelOutputPathPrefix(options, "ref", options.ref_path);
    ref_config.role = RV_SIM_ROLE_REF;
    ref_config.output_path_prefix = ref_output_prefix.c_str();
    ref_ptr = &ref;
  }

  // 先检查 ABI、ISA 和平台标识，再让模型分配设备并加载镜像。
  if (!CheckHandshake(dut, ref_ptr)) return 2;
  for (const auto &target : options.trace_regs) {
    if (target.kind == TraceRegisterTarget::Kind::kGpr &&
        target.index >= dut.info().gpr_count) {
      RunnerLog(true, "trace register is unavailable in this model\n");
      return 2;
    }
  }
  if (options.enable_insttrace) {
    const std::string path =
        (std::filesystem::path(options.log_dir) / "runner-insttrace.bin").string();
    if (!insttrace.Open(path, dut.info())) return 1;
    insttrace_ptr = &insttrace;
  }

  if (!dut.Instantiate(dut_config, image)) return 1;
  if (ref_ptr != nullptr && !ref.Instantiate(ref_config, image)) return 1;

  // 动态模型初始化期间可能安装自己的宿主信号处理器（例如 Spike 的
  // sim_t/htif_t 会接管 SIGINT）。模型全部就绪后重新安装 runner 的处理器，
  // 确保 Ctrl-C 始终在安全退休边界生成统一的 INTERRUPTED 结果报告。
  if (!InstallInterruptHandler()) {
    std::perror("cannot restore SIGINT handler after model initialization");
    return 1;
  }

  Executor executor(dut, ref_ptr, trace_ptr, mtrace_ptr, insttrace_ptr);
  if (options.enable_sdb) {
    SdbContext sdb(dut, executor);
    return sdb.MainLoop();
  }
  return executor.Run();
}

}  // namespace

int main(int argc, char **argv) {
  const int rc = RunMonitor(argc, argv);
  // RunMonitor 的局部模型已全部析构，再关闭 runner 日志。
  RunnerLogClose();
  return rc;
}
