#include "trace.h"

#include <cstdint>

#include "logger.h"
#include "model.h"
#include "riscv_insttrace.h"

namespace {

// 从退休记录和指令编码推导出的控制流字段。
struct ControlFlow {
  std::uint32_t next_pc;
  std::uint32_t target = 0;
  std::uint8_t kind = RV_INSTTRACE_KIND_NONE;
  bool taken = false;
};

bool DecodeControlFlow(const rv_sim_retire_trace_t &retire, DebugAccess &dut,
                       ControlFlow &flow) {
  const std::uint32_t instr = retire.instr;
  const std::uint32_t opcode = instr & 0x7fu;
  if (opcode == 0x6fu) {
    // 重组 J 型立即数并符号扩展，再按 RV32 PC 相对地址计算目标。
    std::uint32_t offset =
        ((instr >> 31) << 20) | (((instr >> 12) & 0xffu) << 12) |
        (((instr >> 20) & 1u) << 11) | (((instr >> 21) & 0x3ffu) << 1);
    if ((offset & 0x100000u) != 0)
      offset |= 0xffe00000u;
    flow.kind = RV_INSTTRACE_KIND_JAL;
    flow.target = retire.pc + offset;
    flow.taken = true;
    return true;
  }
  if (opcode == 0x67u) {
    if (((instr >> 12) & 7u) != 0)
      return true;
    // 退休下一 PC 不受 rd==rs1 时源寄存器已被覆盖的影响。
    flow.kind = RV_INSTTRACE_KIND_JALR;
    flow.target = flow.next_pc;
    flow.taken = true;
    return true;
  }
  if (opcode != 0x63u)
    return true;
  const std::uint32_t funct3 = (instr >> 12) & 7u;
  // 保留的分支编码保持默认类别 NONE。
  if (funct3 == 2 || funct3 == 3)
    return true;

  // B 型立即数编码目标相对 PC 的偏移，最低位为零。
  std::uint32_t offset = ((instr >> 31) << 12) | (((instr >> 7) & 1u) << 11) |
                         (((instr >> 25) & 0x3fu) << 5) |
                         (((instr >> 8) & 0xfu) << 1);
  if ((offset & 0x1000u) != 0)
    offset |= 0xffffe000u;
  flow.kind = RV_INSTTRACE_KIND_BRANCH;
  flow.target = retire.pc + offset;
  flow.taken =
      retire.redirect_valid != 0 && retire.redirect_target_pc == flow.target;
  if (flow.target == retire.pc + 4u && retire.redirect_valid == 0) {
    // 模型可能省略指向 PC+4 的重定向。此时用退休后仍可读取的源 GPR
    // 重算分支条件。
    const std::uint32_t rs1 = (instr >> 15) & 31u;
    const std::uint32_t rs2 = (instr >> 20) & 31u;
    std::uint64_t lhs = 0;
    std::uint64_t rhs = 0;
    if ((rs1 != 0 && dut.ReadRegister(RV_SIM_REG_GPR, rs1, &lhs) != 0) ||
        (rs2 != 0 && dut.ReadRegister(RV_SIM_REG_GPR, rs2, &rhs) != 0)) {
      RunnerLog(true, "insttrace needs GPR debug reads for a branch to PC+4\n");
      return false;
    }
    const std::uint32_t a = static_cast<std::uint32_t>(lhs);
    const std::uint32_t b = static_cast<std::uint32_t>(rhs);
    // 翻转符号位，将有符号大小关系映射成无符号比较。
    switch (funct3) {
    case 0:
      flow.taken = a == b;
      break;
    case 1:
      flow.taken = a != b;
      break;
    case 4:
      flow.taken = (a ^ 0x80000000u) < (b ^ 0x80000000u);
      break;
    case 5:
      flow.taken = (a ^ 0x80000000u) >= (b ^ 0x80000000u);
      break;
    case 6:
      flow.taken = a < b;
      break;
    case 7:
      flow.taken = a >= b;
      break;
    }
  }
  return true;
}

void PutLittleEndian(unsigned char *out, std::uint64_t value, unsigned size) {
  for (unsigned i = 0; i < size; ++i) {
    out[i] = static_cast<unsigned char>(value >> (i * 8));
  }
}

} // namespace

bool TraceOutputs::WriteInstructionTrace(const rv_sim_retire_trace_t &retire,
                                         DebugAccess &dut) {
  ControlFlow flow{
      retire.redirect_valid != 0 ? retire.redirect_target_pc : retire.pc + 4u};
  if (!DecodeControlFlow(retire, dut, flow))
    return false;

  // 显式序列化，避免宿主字节序、bool 表示和结构体填充影响文件格式。
  unsigned char bytes[RV_INSTTRACE_RECORD_SIZE] = {};
  PutLittleEndian(bytes, retire.instid, 8);
  PutLittleEndian(bytes + 8, retire.pc, 4);
  PutLittleEndian(bytes + 12, retire.instr, 4);
  PutLittleEndian(bytes + 16, flow.next_pc, 4);
  PutLittleEndian(bytes + 20, flow.target, 4);
  bytes[24] = flow.kind;
  bytes[25] = flow.taken ? 1 : 0;
  std::fwrite(bytes, 1, sizeof(bytes), insttrace_.get());
  return true;
}
