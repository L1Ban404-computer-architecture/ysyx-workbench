#include "inst_trace.h"

#include <cstdint>
#include <cstring>

#include "debug_access.h"
#include "logger.h"
#include "riscv_insttrace.h"

namespace {

struct InstTraceRecord {
  std::uint64_t instid;
  std::uint32_t pc;
  std::uint32_t instr;
  std::uint32_t next_pc;
  std::uint32_t target = 0;
  std::uint8_t kind = RV_INSTTRACE_KIND_NONE;
  bool taken = false;
};

bool DecodeControlFlow(const rv_sim_retire_trace_t &trace, DebugAccess &dut,
                       InstTraceRecord *record, uint32_t gpr_count) {
  const std::uint32_t instr = trace.instr;
  const std::uint32_t opcode = instr & 0x7fu;
  const std::uint32_t rd = (instr >> 7) & 31u;
  if (opcode == 0x6fu) {
    if (rd >= gpr_count) return true;
    std::uint32_t offset = ((instr >> 31) << 20) |
                           (((instr >> 12) & 0xffu) << 12) |
                           (((instr >> 20) & 1u) << 11) |
                           (((instr >> 21) & 0x3ffu) << 1);
    if ((offset & 0x100000u) != 0) offset |= 0xffe00000u;
    record->kind = RV_INSTTRACE_KIND_JAL;
    record->target = trace.pc + offset;
    record->taken = true;
    return true;
  }
  if (opcode == 0x67u) {
    const std::uint32_t rs1 = (instr >> 15) & 31u;
    if (((instr >> 12) & 7u) != 0 || rd >= gpr_count ||
        rs1 >= gpr_count) return true;
    // 退休下一 PC 不受 rd==rs1 时源寄存器已被覆盖的影响。
    record->kind = RV_INSTTRACE_KIND_JALR;
    record->target = record->next_pc;
    record->taken = true;
    return true;
  }
  if (opcode != 0x63u) return true;
  const std::uint32_t funct3 = (instr >> 12) & 7u;
  const std::uint32_t rs1 = (instr >> 15) & 31u;
  const std::uint32_t rs2 = (instr >> 20) & 31u;
  // 保留编码及 RV32E 越界寄存器的记录仍写出，但不分类为控制流。
  if (funct3 == 2 || funct3 == 3 || rs1 >= gpr_count ||
      rs2 >= gpr_count) return true;

  std::uint32_t offset = ((instr >> 31) << 12) | (((instr >> 7) & 1u) << 11) |
                         (((instr >> 25) & 0x3fu) << 5) |
                         (((instr >> 8) & 0xfu) << 1);
  if ((offset & 0x1000u) != 0) offset |= 0xffffe000u;
  record->kind = RV_INSTTRACE_KIND_BRANCH;
  record->target = trace.pc + offset;
  record->taken = trace.redirect_valid != 0 &&
                  trace.redirect_target_pc == record->target;
  if (record->target == trace.pc + 4u && trace.redirect_valid == 0) {
    // 模型会省略指向 PC+4 的 redirect；分支不写 GPR，退休后仍可读源值。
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
      case 0: record->taken = a == b; break;
      case 1: record->taken = a != b; break;
      case 4: record->taken = (a ^ 0x80000000u) < (b ^ 0x80000000u); break;
      case 5: record->taken = (a ^ 0x80000000u) >= (b ^ 0x80000000u); break;
      case 6: record->taken = a < b; break;
      case 7: record->taken = a >= b; break;
    }
  }
  return true;
}

void PutLittleEndian(unsigned char *out, std::uint64_t value, unsigned size) {
  for (unsigned i = 0; i < size; ++i) {
    out[i] = static_cast<unsigned char>(value >> (i * 8));
  }
}

}  // namespace

InstTraceWriter::~InstTraceWriter() { Close(); }

bool InstTraceWriter::Open(const std::string &path, const rv_sim_model_info_t &info) {
  if (!Close()) return false;
  path_ = path;
  gpr_count_ = info.gpr_count;
  file_ = std::fopen(path.c_str(), "wb");
  if (file_ == nullptr) {
    RunnerLog(true, "cannot open insttrace %s\n", path_.c_str());
    return false;
  }
  unsigned char header[RV_INSTTRACE_HEADER_SIZE] = {};
  std::memcpy(header, RV_INSTTRACE_MAGIC, 4);
  PutLittleEndian(header + 4, RV_INSTTRACE_VERSION, 2);
  PutLittleEndian(header + 6, RV_INSTTRACE_HEADER_SIZE, 2);
  PutLittleEndian(header + 8, RV_INSTTRACE_RECORD_SIZE, 2);
  header[10] = info.xlen;  // xlen
  header[11] = 4;            // instruction_bytes: fixed for RV32I/RV32E.
  PutLittleEndian(header + 12, info.gpr_count, 4);
  PutLittleEndian(header + 16, info.platform_id, 8);
  if (std::fwrite(header, 1, sizeof(header), file_) != sizeof(header)) {
    RunnerLog(true, "cannot write insttrace header %s\n", path_.c_str());
    return false;
  }
  return true;
}

bool InstTraceWriter::Write(const rv_sim_retire_trace_t &trace, DebugAccess &dut) {
  if (file_ == nullptr) return false;
  InstTraceRecord record = {};
  record.instid = trace.instid;
  record.pc = trace.pc;
  record.instr = trace.instr;
  record.next_pc = trace.redirect_valid != 0
                       ? trace.redirect_target_pc : trace.pc + 4u;
  if (!DecodeControlFlow(trace, dut, &record, gpr_count_)) return false;

  // 显式序列化，避免宿主字节序、bool 表示和结构体填充影响文件格式。
  unsigned char bytes[RV_INSTTRACE_RECORD_SIZE] = {};
  PutLittleEndian(bytes, record.instid, 8);
  PutLittleEndian(bytes + 8, record.pc, 4);
  PutLittleEndian(bytes + 12, record.instr, 4);
  PutLittleEndian(bytes + 16, record.next_pc, 4);
  PutLittleEndian(bytes + 20, record.target, 4);
  bytes[24] = record.kind;
  bytes[25] = record.taken ? 1 : 0;
  if (std::fwrite(bytes, 1, sizeof(bytes), file_) != sizeof(bytes)) {
    RunnerLog(true, "cannot write insttrace %s\n", path_.c_str());
    return false;
  }
  return true;
}

bool InstTraceWriter::Close() {
  if (file_ == nullptr) return true;
  bool ok = true;
  if (std::fflush(file_) != 0) {
    RunnerLog(true, "cannot flush insttrace %s\n", path_.c_str());
    ok = false;
  }
  if (std::fclose(file_) != 0) {
    RunnerLog(true, "cannot close insttrace %s\n", path_.c_str());
    ok = false;
  }
  file_ = nullptr;
  return ok;
}
