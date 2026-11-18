#include "core/model.hpp"

#include <cerrno>
#include <cstring>
#include <memory>
#include <new>

#include "isa/riscv32/csr.hpp"
#include "isa/riscv32/executor.hpp"

namespace nemu {
int Model::initialize(const rv_sim_runtime_config_t &config) noexcept {
  if (config.output_path_prefix == nullptr ||
      (config.role != RV_SIM_ROLE_DUT && config.role != RV_SIM_ROLE_REF)) {
    return EINVAL;
  }

  // 普通日志和模型私有产物共享 runner 分配的实例前缀；这里追加固定后缀，避免
  // 模型自行选择文件名而与另一实例冲突。
  constexpr char kLogSuffix[] = ".log";
  const std::size_t prefix_size = std::strlen(config.output_path_prefix);
  if (prefix_size > SIZE_MAX - sizeof(kLogSuffix)) return EOVERFLOW;
  auto log_path = std::unique_ptr<char[]>(
      new (std::nothrow) char[prefix_size + sizeof(kLogSuffix)]);
  if (log_path == nullptr) return ENOMEM;
  std::memcpy(log_path.get(), config.output_path_prefix, prefix_size);
  std::memcpy(log_path.get() + prefix_size, kLogSuffix, sizeof(kLogSuffix));

  int rc = logger_.open(log_path.get(), config.role == RV_SIM_ROLE_DUT);
  if (rc != 0) return rc;
  // 普通存储必须先注册，设备映射的重叠检查才能覆盖完整平台地址图。
  rc = storage_.initialize(address_space_);
  if (rc != 0) return rc;
  const auto device_mode = config.role == RV_SIM_ROLE_DUT
                               ? device::DeviceMode::kFunctional
                               : device::DeviceMode::kReplayOnly;
  rc = devices_.initialize(address_space_, logger_, device_mode);
  if (rc != 0) return rc;
  reset();
  return 0;
}

int Model::loadImage(const void *image, std::size_t size) noexcept {
  return storage_.loadImage(address_space_, image, size);
}

void Model::reset() noexcept {
  // load/reset 明确分离：这里绝不能清空 storage_，否则镜像会在 runner 的
  // create -> load_image -> reset 标准流程中丢失。
  riscv32::resetCpu(cpu_);
  devices_.reset();
  instid_ = 0;
  quit_pending_ = false;
}

__attribute__((flatten)) int Model::execute(rv_sim_retire_trace_t *trace) noexcept {
  if (trace == nullptr) return EINVAL;
  if (quit_pending_) {
    *trace = {};
    return ECANCELED;
  }
  const int rc = riscv32::executeInstruction(cpu_, address_space_, trace);
  if (rc != 0) return rc;
  trace->instid = ++instid_;

  // 当前退休行为先完整发布；窗口关闭在下一次调用以 ECANCELED 通知 runner。
  quit_pending_ = devices_.update();
  return 0;
}

int Model::apply(const rv_sim_retire_trace_t &trace) noexcept {
  // 第一阶段只验证，不允许修改任何可观察状态。这样非法 store 不会造成部分回放。
  std::uint32_t raw_mem_op = 0;
  std::memcpy(&raw_mem_op, &trace.mem_op, sizeof(raw_mem_op));
  if (raw_mem_op > static_cast<std::uint32_t>(RV_SIM_MEM_WRITE)) return EINVAL;
  if (trace.gpr_we && trace.gpr_waddr != 0 &&
      trace.gpr_waddr >= cpu_.gpr.size()) return EINVAL;

  bool apply_store = false;
  if (raw_mem_op != static_cast<std::uint32_t>(RV_SIM_MEM_NONE)) {
    if (trace.mem_size != 1 && trace.mem_size != 2 && trace.mem_size != 4) {
      return EINVAL;
    }
    if (raw_mem_op == static_cast<std::uint32_t>(RV_SIM_MEM_WRITE)) {
      const int rc = storage_.validateReplay(address_space_, trace.mem_addr,
                                             trace.mem_size, &apply_store);
      if (rc != 0) return rc;
    }
  }

  // 第二阶段统一提交。MMIO store 的 validateReplay 会令 apply_store 为 false，
  // 既保留退休行为，又避免重放 UART/SPI 等不可逆设备副作用。
  if (apply_store) {
    storage_.replayWrite(address_space_, trace.mem_addr, trace.mem_size,
                         trace.mem_data);
  }
  if (trace.gpr_we && trace.gpr_waddr != 0) {
    cpu_.gpr[trace.gpr_waddr] = trace.gpr_wdata;
  }
  cpu_.gpr[0] = 0;
  cpu_.mstatus = trace.csr.mstatus;
  cpu_.mtvec = trace.csr.mtvec;
  cpu_.mepc = trace.csr.mepc;
  cpu_.mcause = trace.csr.mcause;
  cpu_.mtval = trace.csr.mtval;
  // trace.pc 是当前退休指令地址；顺序执行默认前进 4 字节，跳转/异常使用重定向值。
  cpu_.pc = trace.redirect_valid ? trace.redirect_target_pc : trace.pc + 4;
  ++instid_;
  return 0;
}

int Model::readRegister(rv_sim_reg_kind_t kind, std::uint32_t index,
                        std::uint64_t *out) const noexcept {
  if (out == nullptr) return EINVAL;
  switch (kind) {
    case RV_SIM_REG_PC: *out = cpu_.pc; return 0;
    case RV_SIM_REG_GPR:
      if (index >= cpu_.gpr.size()) return EINVAL;
      *out = cpu_.gpr[index];
      return 0;
  }
  return EINVAL;
}

int Model::readMemory(std::uint64_t addr, void *buffer,
                      std::size_t size) const noexcept {
  return storage_.debugRead(address_space_, addr, buffer, size);
}

}  // namespace nemu
