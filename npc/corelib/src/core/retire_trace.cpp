#include "core/retire_trace.hpp"

#include <cstring>

#include "memory/address_space.hpp"

namespace mini_soc::core {
namespace {

std::uint32_t memorySize(std::uint32_t encoding) noexcept {
  // RTL 输出 RISC-V funct3 的低两位：00/01/10 分别代表 1/2/4 字节。
  switch (encoding & 3u) {
  case 0:
    return 1;
  case 1:
    return 2;
  case 2:
    return 4;
  default:
    return 0;
  }
}

} // namespace

void ShadowState::reset() noexcept {
  pc = CONFIG_RESET_VECTOR;
  gpr.fill(0);
}

void buildRetireTrace(const rtl::RetireSignals &in,
                      const memory::AddressSpace &address_space,
                      rv_sim_retire_trace_t *out) noexcept {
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
  // MMIO 已由 DUT 执行并可能产生不可重放副作用，reference 应直接同步提交结果。
  if (out->mem_op != RV_SIM_MEM_NONE &&
      address_space.isMmio(out->mem_addr, out->mem_size))
    out->skip_difftest = 1;
}

void commitRetireTrace(const rv_sim_retire_trace_t &trace,
                       ShadowState &shadow) noexcept {
  // 无重定向时 RV32I 指令长度固定为 4；异常/分支目标由退休端口明确给出。
  shadow.pc = trace.redirect_valid ? trace.redirect_target_pc : trace.pc + 4u;
  if (trace.gpr_we && trace.gpr_waddr != 0 &&
      trace.gpr_waddr < shadow.gpr.size())
    shadow.gpr[trace.gpr_waddr] = trace.gpr_wdata;
  // 即使 RTL 调试信号异常声称写 x0，也强制维持 RISC-V 的硬连零语义。
  shadow.gpr[0] = 0;
}

} // namespace mini_soc::core
