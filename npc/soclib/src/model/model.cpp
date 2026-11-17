#include "model.hpp"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <new>

#include "contract.hpp"
#include "verilator/performance_report.hpp"

namespace ysyx_soc {
namespace {

// 防止时钟、复位或 RTL 接线错误导致 runner 永久阻塞在单条指令上。VGA
// sync 后的首次显存访问可能合法等待“当前帧剩余部分 + 一个提交帧”，
// 因此上限要大于两个 800×525 扫描帧。
constexpr std::uint64_t kMaxCyclesPerInstruction = 10000000;

// RTL 调试口使用 log2(bytes) 编码，runner trace 使用实际字节数。
std::uint8_t memorySize(std::uint8_t encoding) noexcept {
  switch (encoding & 3u) {
    case 0: return 1;
    case 1: return 2;
    case 2: return 4;
    default: return 0;
  }
}

}  // namespace

Model::~Model() {
  // 两段式 tick 返回时保持高电平；Flash 和波形仍有效时补齐最终下降沿。
  rtl_.finish(flash_);
}

int Model::initialize(const rv_sim_runtime_config_t &config) noexcept {
  // output_path_prefix 即使未启用波形也属于 ABI 必填项；统一在此校验。
  if (initialized_ || config.output_path_prefix == nullptr) return EINVAL;
  // 本动态库是可执行的完整 SoC DUT，不承担参考模型行为回放。
  if (config.role != RV_SIM_ROLE_DUT) return ENOTSUP;
  try {
    performance_path_ =
        std::string(config.output_path_prefix) + "-perf.log";
  } catch (const std::bad_alloc &) {
    return ENOMEM;
  } catch (...) {
    return EIO;
  }
  const int rc = rtl_.initialize(config.output_path_prefix, flash_);
  if (rc != 0) return rc;
  initialized_ = true;
  resetShadow();
  return 0;
}

int Model::loadImage(const void *image, std::size_t size) noexcept {
  if (!initialized_ || (image == nullptr && size != 0)) return EINVAL;
  if (size > CONFIG_IMAGE_MAX_SIZE) return EFBIG;
  try {
    // 先构造替换对象，再 swap 提交；分配失败时原镜像保持不变。
    std::vector<std::uint8_t> replacement;
    if (size != 0) {
      const auto *bytes = static_cast<const std::uint8_t *>(image);
      replacement.assign(bytes, bytes + size);
    }
    flash_.swap(replacement);
    return 0;
  } catch (const std::bad_alloc &) {
    return ENOMEM;
  } catch (...) {
    return EIO;
  }
}

void Model::resetShadow() noexcept {
  pc_ = CONFIG_RESET_VECTOR;
  gpr_.fill(0);
  quit_pending_ = false;
}

void Model::reset() noexcept {
  // 复位期间 RTL Flash DPI 仍可能被求值，因而必须传入当前镜像。
  rtl_.reset(flash_);
  resetShadow();
}

void Model::buildTrace(const RetireEvent &in,
                       rv_sim_retire_trace_t *out) const noexcept {
  // ABI 结构可能包含保留字段；先清零可保证跨编译器的确定性输出。
  std::memset(out, 0, sizeof(*out));
  out->pc = in.pc;
  out->instr = in.instr;
  out->instid = in.instid;
  out->gpr_we = in.gpr_we;
  out->gpr_waddr = in.gpr_waddr;
  out->gpr_wdata = in.gpr_wdata;
  out->mem_op = static_cast<rv_sim_mem_op_t>(in.mem_op);
  out->mem_addr = in.mem_addr;
  out->mem_data = in.mem_data;
  out->mem_size = memorySize(in.mem_size);
  out->redirect_valid = in.redirect_valid;
  out->redirect_target_pc = in.redirect_target;
  out->csr = {in.mstatus, in.mtvec, in.mepc, in.mcause, in.mtval};
  // MMIO 读取可能随外部引脚或外设时序变化，不能与纯指令 REF 逐值比较。
  if (out->mem_op != RV_SIM_MEM_NONE && isMmio(out->mem_addr, out->mem_size))
    out->skip_difftest = 1;
}

void Model::commitTrace(const rv_sim_retire_trace_t &trace) noexcept {
  // 无重定向时 RV32 基础指令顺序执行；当前核心不支持压缩指令。
  pc_ = trace.redirect_valid ? trace.redirect_target_pc : trace.pc + 4u;
  if (trace.gpr_we && trace.gpr_waddr != 0 && trace.gpr_waddr < gpr_.size())
    gpr_[trace.gpr_waddr] = trace.gpr_wdata;
  // 即便 RTL 调试信号异常声明写 x0，也必须维持 RISC-V 的零寄存器语义。
  gpr_[0] = 0;
}

int Model::execute(rv_sim_retire_trace_t *trace) noexcept {
  if (!initialized_ || trace == nullptr) return EINVAL;
  execution_started_ = true;
  std::memset(trace, 0, sizeof(*trace));
  if (quit_pending_) return ECANCELED;
  bool quit_requested = false;
  // 一个 ABI 调用只允许提交一条指令。流水线空泡只消耗时钟，不产生 trace。
  for (std::uint64_t waited = 0; waited < kMaxCyclesPerInstruction; ++waited) {
    rtl_.tick(flash_);
    quit_requested |= rtl_.quitRequested();
    RetireEvent event;
    if (!rtl_.sampleRetire(&event)) continue;
    buildTrace(event, trace);
    // 当前退休行为先完整发布；窗口关闭在下一次调用以 ECANCELED 通知 runner。
    quit_pending_ = quit_requested;
    commitTrace(*trace);
    return 0;
  }
  // 未退休时不伪造 trace；下一次退休快照会包含这些等待周期。
  return ETIMEDOUT;
}

int Model::readRegister(rv_sim_reg_kind_t kind, std::uint32_t index,
                        std::uint64_t *out) const noexcept {
  if (!initialized_ || out == nullptr) return EINVAL;
  switch (kind) {
    case RV_SIM_REG_PC:
      // PC 表示下一条待执行指令，而不是 RTL 当前流水级的内部 PC。
      *out = pc_;
      return 0;
    case RV_SIM_REG_GPR:
      if (index >= gpr_.size()) return EINVAL;
      *out = gpr_[index];
      return 0;
  }
  return EINVAL;
}

int Model::readMemory(std::uint64_t address, void *buffer,
                      std::size_t size) const noexcept {
  if (!initialized_ || (buffer == nullptr && size != 0)) return EINVAL;
  (void)address;
  // 内存与设备状态只存在于 RTL。为避免调试读取触发总线副作用或返回过期
  // 的宿主镜像，此精简适配层明确不实现任意地址读取。
  return ENOSYS;
}

void Model::dumpPerformanceCounters() const noexcept {
  if (!initialized_ || !execution_started_) return;
  PerformanceCounters counters;
  if (!rtl_.samplePerformanceCounters(&counters)) {
    std::fprintf(stderr, "ysyx-soc: failed to sample performance counters\n");
    return;
  }

  std::fputc('\n', stdout);
  const bool terminal_ok = rtl_report::printTerminalIpc(stdout, counters);
  if (std::fflush(stdout) != 0 || !terminal_ok) {
    std::fprintf(stderr, "ysyx-soc: failed to write IPC to stdout\n");
  }

  std::FILE *file = std::fopen(performance_path_.c_str(), "w");
  if (file == nullptr) {
    std::fprintf(stderr, "ysyx-soc: cannot open performance log %s: %s\n",
                 performance_path_.c_str(), std::strerror(errno));
    return;
  }
  const bool file_ok = rtl_report::printPerformanceLog(file, counters);
  if (std::fclose(file) != 0 || !file_ok) {
    std::fprintf(stderr, "ysyx-soc: failed to write performance log %s\n",
                 performance_path_.c_str());
  }
}

}  // namespace ysyx_soc
