#include "trace.h"

#include <cstdint>
#include <cstring>

#include "logger.h"
#include "model.h"
#include "riscv_insttrace.h"

namespace {

// 内存中的解码结果按磁盘格式逐字段编码。
struct InstTraceRecord {
  std::uint64_t instid;
  std::uint32_t pc;
  std::uint32_t instr;
  std::uint32_t next_pc;
  std::uint32_t target = 0;
  std::uint8_t kind = RV_INSTTRACE_KIND_NONE;
  bool taken = false;
};

bool DecodeControlFlow(const rv_sim_retire_trace_t &retire, DebugAccess &dut,
                       InstTraceRecord *trace_record, uint32_t gpr_count) {
  const std::uint32_t instr = retire.instr;
  const std::uint32_t opcode = instr & 0x7fu;
  const std::uint32_t rd = (instr >> 7) & 31u;
  if (opcode == 0x6fu) {
    if (rd >= gpr_count)
      return true;
    // 重组 J 型立即数并符号扩展，再按 RV32 PC 相对地址计算目标。
    std::uint32_t offset =
        ((instr >> 31) << 20) | (((instr >> 12) & 0xffu) << 12) |
        (((instr >> 20) & 1u) << 11) | (((instr >> 21) & 0x3ffu) << 1);
    if ((offset & 0x100000u) != 0)
      offset |= 0xffe00000u;
    trace_record->kind = RV_INSTTRACE_KIND_JAL;
    trace_record->target = retire.pc + offset;
    trace_record->taken = true;
    return true;
  }
  if (opcode == 0x67u) {
    const std::uint32_t rs1 = (instr >> 15) & 31u;
    if (((instr >> 12) & 7u) != 0 || rd >= gpr_count || rs1 >= gpr_count)
      return true;
    // 退休下一 PC 不受 rd==rs1 时源寄存器已被覆盖的影响。
    trace_record->kind = RV_INSTTRACE_KIND_JALR;
    trace_record->target = trace_record->next_pc;
    trace_record->taken = true;
    return true;
  }
  if (opcode != 0x63u)
    return true;
  const std::uint32_t funct3 = (instr >> 12) & 7u;
  const std::uint32_t rs1 = (instr >> 15) & 31u;
  const std::uint32_t rs2 = (instr >> 20) & 31u;
  // 保留的分支编码或越界 GPR 保持默认类别 NONE。
  if (funct3 == 2 || funct3 == 3 || rs1 >= gpr_count || rs2 >= gpr_count)
    return true;

  // B 型立即数编码目标相对 PC 的偏移，最低位为零。
  std::uint32_t offset = ((instr >> 31) << 12) | (((instr >> 7) & 1u) << 11) |
                         (((instr >> 25) & 0x3fu) << 5) |
                         (((instr >> 8) & 0xfu) << 1);
  if ((offset & 0x1000u) != 0)
    offset |= 0xffffe000u;
  trace_record->kind = RV_INSTTRACE_KIND_BRANCH;
  trace_record->target = retire.pc + offset;
  trace_record->taken = retire.redirect_valid != 0 &&
                        retire.redirect_target_pc == trace_record->target;
  if (trace_record->target == retire.pc + 4u && retire.redirect_valid == 0) {
    // 模型可能省略指向 PC+4 的重定向。此时用退休后仍可读取的源 GPR
    // 重算分支条件。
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
      trace_record->taken = a == b;
      break;
    case 1:
      trace_record->taken = a != b;
      break;
    case 4:
      trace_record->taken = (a ^ 0x80000000u) < (b ^ 0x80000000u);
      break;
    case 5:
      trace_record->taken = (a ^ 0x80000000u) >= (b ^ 0x80000000u);
      break;
    case 6:
      trace_record->taken = a < b;
      break;
    case 7:
      trace_record->taken = a >= b;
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

void TraceOutputs::OpenInstructionTrace(const std::string &path,
                                        const rv_sim_model_info_t &info) {
  insttrace_.reset(std::fopen(path.c_str(), "wb"));
  // 文件头布局由 riscv_insttrace.h 定义，后续记录用于离线取指分析。
  unsigned char header[RV_INSTTRACE_HEADER_SIZE] = {};
  std::memcpy(header, RV_INSTTRACE_MAGIC, 4);
  PutLittleEndian(header + 4, RV_INSTTRACE_VERSION, 2);
  PutLittleEndian(header + 6, RV_INSTTRACE_HEADER_SIZE, 2);
  PutLittleEndian(header + 8, RV_INSTTRACE_RECORD_SIZE, 2);
  header[10] = info.xlen;
  header[11] = 4; // 当前轨迹格式中每条指令的编码固定为 4 字节
  PutLittleEndian(header + 12, info.gpr_count, 4);
  PutLittleEndian(header + 16, info.platform_id, 8);
  std::fwrite(header, 1, sizeof(header), insttrace_.get());
}

bool TraceOutputs::WriteInstructionTrace(const rv_sim_retire_trace_t &retire,
                                         DebugAccess &dut) {
  InstTraceRecord trace_record = {};
  trace_record.instid = retire.instid;
  trace_record.pc = retire.pc;
  trace_record.instr = retire.instr;
  trace_record.next_pc =
      retire.redirect_valid != 0 ? retire.redirect_target_pc : retire.pc + 4u;
  if (!DecodeControlFlow(retire, dut, &trace_record, gpr_count_))
    return false;

  // 显式序列化，避免宿主字节序、bool 表示和结构体填充影响文件格式。
  unsigned char bytes[RV_INSTTRACE_RECORD_SIZE] = {};
  PutLittleEndian(bytes, trace_record.instid, 8);
  PutLittleEndian(bytes + 8, trace_record.pc, 4);
  PutLittleEndian(bytes + 12, trace_record.instr, 4);
  PutLittleEndian(bytes + 16, trace_record.next_pc, 4);
  PutLittleEndian(bytes + 20, trace_record.target, 4);
  bytes[24] = trace_record.kind;
  bytes[25] = trace_record.taken ? 1 : 0;
  std::fwrite(bytes, 1, sizeof(bytes), insttrace_.get());
  return true;
}
