#include "core/retire_record.hpp"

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

void buildRetireRecord(const rtl::RetireSignals &in,
                      const memory::AddressSpace &address_space,
                      rv_sim_retire_trace_t *out_retire) noexcept {
  std::memset(out_retire, 0, sizeof(*out_retire));
  out_retire->pc = in.pc;
  out_retire->instr = in.instr;
  out_retire->instid = in.instid;
  out_retire->gpr_we = in.gpr_we;
  out_retire->gpr_waddr = in.gpr_waddr;
  out_retire->gpr_wdata = in.gpr_wdata;
  out_retire->mem_op = static_cast<rv_sim_mem_op_t>(in.mem_op);
  out_retire->mem_addr = in.mem_addr;
  out_retire->mem_data = in.mem_data;
  out_retire->mem_size = memorySize(in.mem_size);
  out_retire->redirect_valid = in.redirect_valid;
  out_retire->redirect_target_pc = in.redirect_target;
  out_retire->csr = {in.mstatus, in.mtvec, in.mepc, in.mcause, in.mtval};
  // MMIO 已由 DUT 执行并可能产生不可重放副作用，reference 应直接同步提交结果。
  if (out_retire->mem_op != RV_SIM_MEM_NONE &&
      address_space.isMmio(out_retire->mem_addr, out_retire->mem_size))
    out_retire->skip_difftest = 1;
}

void commitRetireRecord(const rv_sim_retire_trace_t &retire,
                        ShadowState &shadow) noexcept {
  // 无重定向时 RV32I 指令长度固定为 4；异常/分支目标由退休端口明确给出。
  shadow.pc = retire.redirect_valid ? retire.redirect_target_pc : retire.pc + 4u;
  if (retire.gpr_we && retire.gpr_waddr != 0 &&
      retire.gpr_waddr < shadow.gpr.size())
    shadow.gpr[retire.gpr_waddr] = retire.gpr_wdata;
  // 即使 RTL 调试信号异常声称写 x0，也强制维持 RISC-V 的硬连零语义。
  shadow.gpr[0] = 0;
}

} // namespace mini_soc::core
