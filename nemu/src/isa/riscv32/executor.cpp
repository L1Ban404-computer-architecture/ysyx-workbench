#include "isa/riscv32/executor.hpp"

#include <cerrno>
#include <cstdint>

#include "isa/riscv32/csr.hpp"
#include "isa/riscv32/instruction_pattern.hpp"

namespace nemu::riscv32 {
namespace {

constexpr Word bitMask(unsigned width) noexcept {
  // width==32 单独处理，避免 C++ 中左移等于类型宽度的未定义行为。
  return width == 32 ? UINT32_MAX : (Word{1} << width) - 1;
}

constexpr Word bitSlice(Word value, unsigned hi, unsigned lo) noexcept {
  return (value >> lo) & bitMask(hi - lo + 1);
}

template <unsigned Width>
constexpr Word signExtend(Word value) noexcept {
  static_assert(Width > 0 && Width <= 32);
  if constexpr (Width == 32) return value;
  // (x ^ sign) - sign 在无符号域内完成二补码符号扩展，无实现定义右移。
  const Word sign = Word{1} << (Width - 1);
  return (value ^ sign) - sign;
}

/// 指令字段布局；kC 表示 CSR immediate，kN 表示不需要通用操作数。
enum class OperandType { kI, kU, kS, kR, kB, kJ, kC, kN };

enum ExceptionCause : Word {
  kInstructionAddressMisaligned = 0,
  kInstructionAccessFault = 1,
  kIllegalInstruction = 2,
  kBreakpoint = 3,
  kLoadAddressMisaligned = 4,
  kLoadAccessFault = 5,
  kStoreAddressMisaligned = 6,
  kStoreAccessFault = 7,
  kEcallM = 11,
};

class InstructionExecution {
 public:
  InstructionExecution(Cpu &cpu, memory::AddressSpace &space,
                       Decode &decode) noexcept
      : cpu_(cpu), space_(space), decode_(decode) {}

  __attribute__((always_inline)) void execute() noexcept {
    // 每次执行从全零 Decode 开始，确保未发生的行为在 trace 中保持 false/0。
    decode_.pc = cpu_.pc;
    decode_.snpc = decode_.pc;
    decode_.trace.pc = decode_.pc;

    if ((decode_.pc & 3u) != 0) {
      // 本模型只支持 32 位指令，不支持 C 扩展，因此取指地址必须四字节对齐。
      decode_.snpc = decode_.pc + 4;
      decode_.dnpc = decode_.snpc;
      raise(kInstructionAddressMisaligned, decode_.pc);
    } else {
      Word instruction = 0;
      if (physicalRead(decode_.pc, 4, memory::Permission::kExecute,
                       &instruction) != memory::AccessStatus::kOk) {
        decode_.snpc = decode_.pc + 4;
        decode_.dnpc = decode_.snpc;
        raise(kInstructionAccessFault, decode_.pc);
      } else {
        // 只有成功取指后 instruction 才进入退休记录；访问异常保留默认 0。
        decode_.instruction = instruction;
        decode_.snpc = decode_.pc + 4;
        decodeAndExecute();
      }
    }
    finishTrace();
  }

 private:
  memory::AccessStatus physicalRead(Address addr, unsigned len,
                                    memory::Permission permission,
                                    Word *data) noexcept {
    memory::RegionKind kind = memory::RegionKind::kMemory;
    const auto status = space_.read(addr, len, permission, data, &kind);
    // MMIO 结果可能依赖宿主设备状态，差分框架需跳过该条的严格对比。
    if (status == memory::AccessStatus::kOk &&
        kind == memory::RegionKind::kMmio) skip_difftest_ = true;
    return status;
  }

  memory::AccessStatus physicalWrite(Address addr, unsigned len,
                                     Word data) noexcept {
    memory::RegionKind kind = memory::RegionKind::kMemory;
    const auto status = space_.write(addr, len, data, &kind);
    if (status == memory::AccessStatus::kOk &&
        kind == memory::RegionKind::kMmio) skip_difftest_ = true;
    return status;
  }

  void raise(Word cause, Word tval) noexcept {
    // 一条指令只提交最先产生的异常，后续辅助逻辑不得覆盖根因。
    if (decode_.exception.valid) return;
    decode_.exception = {true, cause, tval, decode_.pc};
  }

  void finishTrace() noexcept {
    decode_.trace.instr = decode_.instruction;
    if (decode_.exception.valid) {
      // 异常使本条指令的 GPR/内存副作用无效，再由统一 trap 入口更新 CSR 和 PC。
      decode_.dnpc = raiseTrap(cpu_, decode_.exception.cause,
                               decode_.exception.epc);
      cpu_.mtval = decode_.exception.tval;
      decode_.trace.gpr_we = false;
      decode_.trace.mem_op = RV_SIM_MEM_NONE;
    }
    if (decode_.dnpc != decode_.snpc) {
      // 分支未跳转时 dnpc==snpc，不产生冗余 redirect。
      decode_.trace.redirect_valid = true;
      decode_.trace.redirect_target_pc = decode_.dnpc;
    }
    decode_.trace.csr = {cpu_.mstatus, cpu_.mtvec, cpu_.mepc,
                         cpu_.mcause, cpu_.mtval};
    decode_.trace.skip_difftest = skip_difftest_;
    cpu_.pc = decode_.dnpc;
  }

  __attribute__((always_inline)) void decodeAndExecute() noexcept {
    Decode &s = decode_;
    s.dnpc = s.snpc;
    const Word instruction = s.instruction;
    const unsigned shamt = bitSlice(instruction, 24, 20);

    auto invalid = [&] { raise(kIllegalInstruction, instruction); };
    auto writeRegister = [&](int rd, Word value) {
      // x0 写入静默丢弃；异常发生后同一指令的寄存器结果也不得提交。
      if (!s.exception.valid && rd != 0) {
        s.trace.gpr_we = true;
        s.trace.gpr_waddr = static_cast<std::uint8_t>(rd);
        s.trace.gpr_wdata = value;
        cpu_.gpr[static_cast<std::size_t>(rd)] = value;
      }
    };
    auto memoryRead = [&](Address addr, unsigned len) -> Word {
      // 对齐异常属于 ISA 语义，必须优先于总线映射/权限错误。
      if ((addr & (len - 1)) != 0) {
        raise(kLoadAddressMisaligned, addr);
        return 0;
      }
      Word data = 0;
      if (physicalRead(addr, len, memory::Permission::kRead, &data) !=
          memory::AccessStatus::kOk) {
        raise(kLoadAccessFault, addr);
        return 0;
      }
      s.trace.mem_op = RV_SIM_MEM_READ;
      s.trace.mem_size = static_cast<std::uint8_t>(len);
      s.trace.mem_addr = addr;
      s.trace.mem_data = data;
      return data;
    };
    auto memoryWrite = [&](Address addr, unsigned len, Word data) {
      if ((addr & (len - 1)) != 0) {
        raise(kStoreAddressMisaligned, addr);
        return;
      }
      if (physicalWrite(addr, len, data) != memory::AccessStatus::kOk) {
        raise(kStoreAccessFault, addr);
        return;
      }
      s.trace.mem_op = RV_SIM_MEM_WRITE;
      s.trace.mem_size = static_cast<std::uint8_t>(len);
      s.trace.mem_addr = addr;
      s.trace.mem_data = data;
    };
    auto controlTarget = [&](Address target) {
      // 跳转目标同样按 IALIGN=32 检查；失败时保留顺序 dnpc 供 trap 覆盖。
      if ((target & 3u) != 0) {
        raise(kInstructionAddressMisaligned, target);
        return false;
      }
      s.dnpc = target;
      return true;
    };
    auto operands = [&](OperandType type, int *rd, Word *src1, Word *src2,
                        Word *imm) {
      const int rs1 = static_cast<int>(bitSlice(instruction, 19, 15));
      const int rs2 = static_cast<int>(bitSlice(instruction, 24, 20));
      *rd = static_cast<int>(bitSlice(instruction, 11, 7));
      // RV32E 编译时只有 16 个 GPR，编码引用 x16-x31 必须作为非法指令处理。
      bool valid = true;
      switch (type) {
        // 立即数在无符号 Word 中完成拼接；后续加法自然遵循 RV32 模 2^32 语义。
        case OperandType::kI: valid = rs1 < CONFIG_GPR_COUNT && *rd < CONFIG_GPR_COUNT; break;
        case OperandType::kU: valid = *rd < CONFIG_GPR_COUNT; break;
        case OperandType::kS: valid = rs1 < CONFIG_GPR_COUNT && rs2 < CONFIG_GPR_COUNT; break;
        case OperandType::kR: valid = rs1 < CONFIG_GPR_COUNT && rs2 < CONFIG_GPR_COUNT && *rd < CONFIG_GPR_COUNT; break;
        case OperandType::kB: valid = rs1 < CONFIG_GPR_COUNT && rs2 < CONFIG_GPR_COUNT; break;
        case OperandType::kJ: valid = *rd < CONFIG_GPR_COUNT; break;
        case OperandType::kC: valid = *rd < CONFIG_GPR_COUNT; break;
        case OperandType::kN: break;
      }
      if (!valid) return false;
      switch (type) {
        case OperandType::kI:
          *src1 = cpu_.gpr[rs1]; *imm = signExtend<12>(bitSlice(instruction, 31, 20)); break;
        case OperandType::kU:
          *imm = bitSlice(instruction, 31, 12) << 12; break;
        case OperandType::kS:
          *src1 = cpu_.gpr[rs1]; *src2 = cpu_.gpr[rs2];
          *imm = (signExtend<7>(bitSlice(instruction, 31, 25)) << 5) |
                 bitSlice(instruction, 11, 7); break;
        case OperandType::kR:
          *src1 = cpu_.gpr[rs1]; *src2 = cpu_.gpr[rs2]; break;
        case OperandType::kB:
          *src1 = cpu_.gpr[rs1]; *src2 = cpu_.gpr[rs2];
          *imm = (signExtend<1>(bitSlice(instruction, 31, 31)) << 12) |
                 (bitSlice(instruction, 7, 7) << 11) |
                 (bitSlice(instruction, 30, 25) << 5) |
                 (bitSlice(instruction, 11, 8) << 1); break;
        case OperandType::kJ:
          *imm = (signExtend<1>(bitSlice(instruction, 31, 31)) << 20) |
                 (bitSlice(instruction, 19, 12) << 12) |
                 (bitSlice(instruction, 20, 20) << 11) |
                 (bitSlice(instruction, 30, 21) << 1); break;
        case OperandType::kC:
        case OperandType::kN: break;
      }
      return true;
    };

// 规则按 ISA 功能组排列。name 仅标明指令助记符以增强可读性；pattern 在编译期
// 生成 mask/key。命中后提取一次操作数，执行 body 并立即返回。
#define MATCH(pattern, name, type, body) do { \
    constexpr auto decoded_pattern = makeInstructionPattern(pattern); \
    if (matches(instruction, decoded_pattern)) { \
      int rd = 0; Word src1 = 0, src2 = 0, imm = 0; \
      if (!operands(OperandType::type, &rd, &src1, &src2, &imm)) invalid(); \
      else { body; } \
      cpu_.gpr[0] = 0; \
      return; \
    } \
  } while (false)

    // U/J：高位立即数与直接跳转。
    MATCH("??????? ????? ????? ??? ????? 01101 11", lui, kU, writeRegister(rd, imm));
    MATCH("??????? ????? ????? ??? ????? 00101 11", auipc, kU, writeRegister(rd, s.pc + imm));
    MATCH("??????? ????? ????? ??? ????? 11011 11", jal, kJ, if (controlTarget(s.pc + imm)) writeRegister(rd, s.snpc));
    MATCH("??????? ????? ????? 000 ????? 11001 11", jalr, kI, if (controlTarget((src1 + imm) & ~Word{1})) writeRegister(rd, s.snpc));
    // 条件分支：有符号和无符号比较均直接作用于同一 Word 位模式。
    MATCH("??????? ????? ????? 000 ????? 11000 11", beq, kB, if (src1 == src2) controlTarget(s.pc + imm));
    MATCH("??????? ????? ????? 001 ????? 11000 11", bne, kB, if (src1 != src2) controlTarget(s.pc + imm));
    MATCH("??????? ????? ????? 100 ????? 11000 11", blt, kB, if (static_cast<std::int32_t>(src1) < static_cast<std::int32_t>(src2)) controlTarget(s.pc + imm));
    MATCH("??????? ????? ????? 101 ????? 11000 11", bge, kB, if (static_cast<std::int32_t>(src1) >= static_cast<std::int32_t>(src2)) controlTarget(s.pc + imm));
    MATCH("??????? ????? ????? 110 ????? 11000 11", bltu, kB, if (src1 < src2) controlTarget(s.pc + imm));
    MATCH("??????? ????? ????? 111 ????? 11000 11", bgeu, kB, if (src1 >= src2) controlTarget(s.pc + imm));
    // Load/store：窄 load 在读回后按指令类型扩展，store 只提交低位字节。
    MATCH("??????? ????? ????? 000 ????? 00000 11", lb, kI, writeRegister(rd, signExtend<8>(memoryRead(src1 + imm, 1))));
    MATCH("??????? ????? ????? 001 ????? 00000 11", lh, kI, writeRegister(rd, signExtend<16>(memoryRead(src1 + imm, 2))));
    MATCH("??????? ????? ????? 010 ????? 00000 11", lw, kI, writeRegister(rd, memoryRead(src1 + imm, 4)));
    MATCH("??????? ????? ????? 100 ????? 00000 11", lbu, kI, writeRegister(rd, memoryRead(src1 + imm, 1)));
    MATCH("??????? ????? ????? 101 ????? 00000 11", lhu, kI, writeRegister(rd, memoryRead(src1 + imm, 2)));
    MATCH("??????? ????? ????? 000 ????? 01000 11", sb, kS, memoryWrite(src1 + imm, 1, src2));
    MATCH("??????? ????? ????? 001 ????? 01000 11", sh, kS, memoryWrite(src1 + imm, 2, src2));
    MATCH("??????? ????? ????? 010 ????? 01000 11", sw, kS, memoryWrite(src1 + imm, 4, src2));
    // OP-IMM：移位量来自指令固定字段，模式同时约束 funct7。
    MATCH("??????? ????? ????? 000 ????? 00100 11", addi, kI, writeRegister(rd, src1 + imm));
    MATCH("??????? ????? ????? 010 ????? 00100 11", slti, kI, writeRegister(rd, static_cast<std::int32_t>(src1) < static_cast<std::int32_t>(imm)));
    MATCH("??????? ????? ????? 011 ????? 00100 11", sltiu, kI, writeRegister(rd, src1 < imm));
    MATCH("??????? ????? ????? 100 ????? 00100 11", xori, kI, writeRegister(rd, src1 ^ imm));
    MATCH("??????? ????? ????? 110 ????? 00100 11", ori, kI, writeRegister(rd, src1 | imm));
    MATCH("??????? ????? ????? 111 ????? 00100 11", andi, kI, writeRegister(rd, src1 & imm));
    MATCH("0000000 ????? ????? 001 ????? 00100 11", slli, kI, writeRegister(rd, src1 << shamt));
    MATCH("0000000 ????? ????? 101 ????? 00100 11", srli, kI, writeRegister(rd, src1 >> shamt));
    MATCH("0100000 ????? ????? 101 ????? 00100 11", srai, kI, writeRegister(rd, static_cast<Word>(static_cast<std::int32_t>(src1) >> shamt)));
    // OP：寄存器移位显式掩码到 RV32 的 5 位 shamt。
    MATCH("0000000 ????? ????? 000 ????? 01100 11", add, kR, writeRegister(rd, src1 + src2));
    MATCH("0100000 ????? ????? 000 ????? 01100 11", sub, kR, writeRegister(rd, src1 - src2));
    MATCH("0000000 ????? ????? 001 ????? 01100 11", sll, kR, writeRegister(rd, src1 << (src2 & 31)));
    MATCH("0000000 ????? ????? 010 ????? 01100 11", slt, kR, writeRegister(rd, static_cast<std::int32_t>(src1) < static_cast<std::int32_t>(src2)));
    MATCH("0000000 ????? ????? 011 ????? 01100 11", sltu, kR, writeRegister(rd, src1 < src2));
    MATCH("0000000 ????? ????? 100 ????? 01100 11", xor, kR, writeRegister(rd, src1 ^ src2));
    MATCH("0000000 ????? ????? 101 ????? 01100 11", srl, kR, writeRegister(rd, src1 >> (src2 & 31)));
    MATCH("0100000 ????? ????? 101 ????? 01100 11", sra, kR, writeRegister(rd, static_cast<Word>(static_cast<std::int32_t>(src1) >> (src2 & 31))));
    MATCH("0000000 ????? ????? 110 ????? 01100 11", or, kR, writeRegister(rd, src1 | src2));
    MATCH("0000000 ????? ????? 111 ????? 01100 11", and, kR, writeRegister(rd, src1 & src2));
    // FENCE 在单线程、顺序执行的模型中无需额外动作。
    MATCH("??????? ????? ????? 000 ????? 00011 11", fence, kN, (void)0);
    // The retirement ABI reports FENCE.I serialization as a redirect to pc+4.
    MATCH("??????? ????? ????? 001 ????? 00011 11", fence_i, kN, {
      s.trace.redirect_valid = true;
      s.trace.redirect_target_pc = s.snpc;
    });
    // CSR 原子读改写。rs1/zimm 为 0 时 CSRRS/CSRRC 不执行写入。
    MATCH("??????? ????? ????? 001 ????? 11100 11", csrrw, kI, {
      Word old = 0; const auto csr = bitSlice(instruction, 31, 20);
      if (!readCsr(cpu_, csr, &old) || !writeCsr(cpu_, csr, src1)) invalid(); else writeRegister(rd, old);
    });
    MATCH("??????? ????? ????? 010 ????? 11100 11", csrrs, kI, {
      Word old = 0; const auto csr = bitSlice(instruction, 31, 20);
      if (!readCsr(cpu_, csr, &old) || (bitSlice(instruction, 19, 15) != 0 && !writeCsr(cpu_, csr, old | src1))) invalid(); else writeRegister(rd, old);
    });
    MATCH("??????? ????? ????? 011 ????? 11100 11", csrrc, kI, {
      Word old = 0; const auto csr = bitSlice(instruction, 31, 20);
      if (!readCsr(cpu_, csr, &old) || (bitSlice(instruction, 19, 15) != 0 && !writeCsr(cpu_, csr, old & ~src1))) invalid(); else writeRegister(rd, old);
    });
    MATCH("??????? ????? ????? 101 ????? 11100 11", csrrwi, kC, {
      Word old = 0; const Word zimm = bitSlice(instruction, 19, 15); const auto csr = bitSlice(instruction, 31, 20);
      if (!readCsr(cpu_, csr, &old) || !writeCsr(cpu_, csr, zimm)) invalid(); else writeRegister(rd, old);
    });
    MATCH("??????? ????? ????? 110 ????? 11100 11", csrrsi, kC, {
      Word old = 0; const Word zimm = bitSlice(instruction, 19, 15); const auto csr = bitSlice(instruction, 31, 20);
      if (!readCsr(cpu_, csr, &old) || (zimm != 0 && !writeCsr(cpu_, csr, old | zimm))) invalid(); else writeRegister(rd, old);
    });
    MATCH("??????? ????? ????? 111 ????? 11100 11", csrrci, kC, {
      Word old = 0; const Word zimm = bitSlice(instruction, 19, 15); const auto csr = bitSlice(instruction, 31, 20);
      if (!readCsr(cpu_, csr, &old) || (zimm != 0 && !writeCsr(cpu_, csr, old & ~zimm))) invalid(); else writeRegister(rd, old);
    });
    // SYSTEM：ecall/ebreak/mret。EBREAK 只提交 breakpoint trap，终止含义由 runner 解释。
    MATCH("0000000 00000 00000 000 00000 11100 11", ecall, kN, raise(kEcallM, 0));
    MATCH("0000000 00001 00000 000 00000 11100 11", ebreak, kN,
          raise(kBreakpoint, 0));
    MATCH("0011000 00010 00000 000 00000 11100 11", mret, kN, {
      if ((cpu_.mepc & 3u) != 0) raise(kInstructionAddressMisaligned, cpu_.mepc);
      else s.dnpc = returnFromTrap(cpu_);
    });
    invalid();
    cpu_.gpr[0] = 0;
#undef MATCH
  }

  Cpu &cpu_;
  memory::AddressSpace &space_;
  Decode &decode_;
  bool skip_difftest_ = false;
};

}  // namespace

__attribute__((flatten)) int Executor::execute(
    Cpu &cpu, memory::AddressSpace &space,
    rv_sim_retire_trace_t *trace) noexcept {
  if (trace == nullptr) return EINVAL;
  Decode decode{};
  InstructionExecution instruction(cpu, space, decode);
  instruction.execute();
  *trace = decode.trace;
  return 0;
}

}  // namespace nemu::riscv32
