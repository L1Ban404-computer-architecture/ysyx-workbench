#include "core/model.hpp"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <new>
#include <string>

#include "rtl/performance_report.hpp"

namespace mini_soc::core {
namespace {
// 防止 RTL 死锁令单次 ABI 调用永久阻塞；该上限远高于正常指令延迟。
constexpr std::uint64_t kMaxCyclesPerInstruction = 100000;
}

int Model::initialize(const rv_sim_runtime_config_t &config) noexcept {
  if (initialized_ || config.output_path_prefix == nullptr)
    return EINVAL;
  if (config.role != RV_SIM_ROLE_DUT)
    return ENOTSUP;
  try {
    // runner 为每个实例提供唯一前缀，日志和波形均从此前缀派生以免并发覆盖。
    const std::string log_path =
        std::string(config.output_path_prefix) + ".log";
    performance_path_ = std::string(config.output_path_prefix) + "-perf.log";
    int rc = logger_.open(log_path.c_str(), config.role == RV_SIM_ROLE_DUT);
    if (rc != 0)
      return rc;
    rc = storage_.initialize(address_space_);
    if (rc != 0)
      return rc;
    rc = devices_.initialize(address_space_, logger_);
    if (rc != 0)
      return rc;
    rc = harness_.initialize(config.output_path_prefix);
    if (rc != 0)
      return rc;
    // 所有可能失败的子系统均成功后才发布 initialized_。
    initialized_ = true;
    reset();
    return 0;
  } catch (const std::bad_alloc &) {
    return ENOMEM;
  } catch (...) {
    return EIO;
  }
}

int Model::loadImage(const void *image, std::size_t size) noexcept {
  return initialized_ ? storage_.loadImage(address_space_, image, size)
                      : EINVAL;
}

void Model::reset() noexcept {
  // 存储不在 reset 中清零：runner 的 create -> load_image -> reset 顺序必须保留镜像。
  devices_.reset();
  harness_.reset(address_space_.target());
  shadow_.reset();
  quit_pending_ = false;
}

int Model::execute(rv_sim_retire_trace_t *trace) noexcept {
  if (!initialized_ || trace == nullptr)
    return EINVAL;
  execution_started_ = true;
  std::memset(trace, 0, sizeof(*trace));
  if (quit_pending_) return ECANCELED;
  for (std::uint64_t waited = 0; waited < kMaxCyclesPerInstruction; ++waited) {
    harness_.tick(address_space_.target());
    rtl::RetireSignals retired;
    if (harness_.sampleRetire(&retired)) {
      buildRetireTrace(retired, address_space_, trace);
      // 当前退休行为先完整发布；窗口关闭在下一次调用以 ECANCELED 通知 runner。
      quit_pending_ = devices_.update();
      commitRetireTrace(*trace, shadow_);
      return 0;
    }
  }
  // 未观察到退休时不伪造 trace；下一次退休快照会包含这些等待周期。
  return ETIMEDOUT;
}

int Model::readRegister(rv_sim_reg_kind_t kind, std::uint32_t index,
                        std::uint64_t *out) const noexcept {
  if (!initialized_ || out == nullptr)
    return EINVAL;
  switch (kind) {
  case RV_SIM_REG_PC:
    *out = shadow_.pc;
    return 0;
  case RV_SIM_REG_GPR:
    if (index >= shadow_.gpr.size())
      return EINVAL;
    *out = shadow_.gpr[index];
    return 0;
  }
  return EINVAL;
}

int Model::readMemory(std::uint64_t addr, void *buffer,
                      std::size_t size) const noexcept {
  return initialized_ ? storage_.debugRead(address_space_, addr, buffer, size)
                      : EINVAL;
}

void Model::dumpPerformanceCounters() const noexcept {
  if (!initialized_ || !execution_started_) return;
  rtl::PerformanceCounters counters;
  if (!harness_.samplePerformanceCounters(&counters)) {
    std::fprintf(stderr, "mini-soc: failed to sample performance counters\n");
    return;
  }

  std::fputc('\n', stdout);
  const bool terminal_ok = rtl::printTerminalIpc(stdout, counters);
  if (std::fflush(stdout) != 0 || !terminal_ok) {
    std::fprintf(stderr, "mini-soc: failed to write IPC to stdout\n");
  }

  std::FILE *file = std::fopen(performance_path_.c_str(), "w");
  if (file == nullptr) {
    std::fprintf(stderr, "mini-soc: cannot open performance log %s: %s\n",
                 performance_path_.c_str(), std::strerror(errno));
    return;
  }
  const bool file_ok = rtl::printPerformanceLog(file, counters);
  if (std::fclose(file) != 0 || !file_ok) {
    std::fprintf(stderr, "mini-soc: failed to write performance log %s\n",
                 performance_path_.c_str());
  }
}

} // namespace mini_soc::core
