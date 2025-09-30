package core

import chisel3._

class Imms extends Bundle {
  val I = UInt(32.W)
  val S = UInt(32.W)
  val B = UInt(32.W)
  val U = UInt(32.W)
  val J = UInt(32.W)
}

object Opcodes {
  val OP_LUI      = "b0110111".U(7.W)
  val OP_AUIPC    = "b0010111".U(7.W)
  val OP_JAL      = "b1101111".U(7.W)
  val OP_JALR     = "b1100111".U(7.W)
  val OP_BRANCH   = "b1100011".U(7.W)
  val OP_LOAD     = "b0000011".U(7.W)
  val OP_STORE    = "b0100011".U(7.W)
  val OP_OP_IMM   = "b0010011".U(7.W)
  val OP_OP       = "b0110011".U(7.W)
  val OP_MISC_MEM = "b0001111".U(7.W)
  val OP_SYSTEM   = "b1110011".U(7.W)
}

object Funct3 {
  val F3_ADD_SUB = "b000".U(3.W)
  val F3_SLL     = "b001".U(3.W)
  val F3_SLT     = "b010".U(3.W)
  val F3_SLTU    = "b011".U(3.W)
  val F3_XOR     = "b100".U(3.W)
  val F3_SRL_SRA = "b101".U(3.W)
  val F3_OR      = "b110".U(3.W)
  val F3_AND     = "b111".U(3.W)

  val F3_BEQ  = "b000".U(3.W)
  val F3_BNE  = "b001".U(3.W)
  val F3_BLT  = "b100".U(3.W)
  val F3_BGE  = "b101".U(3.W)
  val F3_BLTU = "b110".U(3.W)
  val F3_BGEU = "b111".U(3.W)

  val F3_LB_SB = "b000".U(3.W)
  val F3_LH_SH = "b001".U(3.W)
  val F3_LW_SW = "b010".U(3.W)
  val F3_LBU   = "b100".U(3.W)
  val F3_LHU   = "b101".U(3.W)
}

object Funct7 {
  val F7_ZERO = "b0000000".U(7.W)
  val F7_SUB  = "b0100000".U(7.W)
  val F7_SRA  = "b0100000".U(7.W)
  val F7_SRAI = "b0100000".U(7.W)
}

object AluOp {
  val ALU_ADD  = "b0000".U
  val ALU_SUB  = "b0001".U
  val ALU_AND  = "b0010".U
  val ALU_OR   = "b0011".U
  val ALU_XOR  = "b0100".U
  val ALU_SLL  = "b0101".U
  val ALU_SRL  = "b0110".U
  val ALU_SRA  = "b0111".U
  val ALU_SLT  = "b1000".U
  val ALU_SLTU = "b1001".U
}

class PcConBus extends Bundle {
  val pc_sel    = UInt(2.W)  // pc selection for branch/jump
  val pc_offset = UInt(32.W) // target pc from pc + offset
  val pc_alu    = UInt(32.W) // target pc from jalr
}

class InstBus extends Bundle {
  val inst     = UInt(32.W) // instruction
  val pc       = UInt(32.W) // current PC
  val pc_plus4 = UInt(32.W) // current PC + 4
}

class AluConBus extends Bundle {
  val alu_op      = UInt(4.W)  // ALU operation code
  val data1_sel   = Bool()     // 0: from register1, 1: from zero
  val data2_sel   = Bool()     // 0: from register2, 1: from immediate
  val auipc       = Bool()     // is auipc instruction
  val src1        = UInt(32.W) // source operand 1
  val src2        = UInt(32.W) // source operand 2
  val imm         = UInt(32.W) // immediate value
  val pc          = UInt(32.W) // current PC
  val jump_branch = UInt(2.W)  // is jump instruction
}

class MemConBus extends Bundle {
  val mem_wen  = Bool()     // memory write enable
  val wdata    = UInt(32.W) // data to write to memory
  val byte_sel = UInt(2.W)  // byte selection for load/store
  val sign_sel = Bool()     // sign extension for load
}

class RegBackBus extends Bundle {
  val wen     = Bool()     // write enable for register file
  val waddr   = UInt(32.W) // write address for register file
  val reg_sel = UInt(2.W)  // Write-back control signal
  val wdata   = UInt(2.W)  // Write data for register file
}

class ResultBus extends Bundle {
  val auipcResult = UInt(32.W) // AUIPC result
  val aluResult   = UInt(32.W) // write enable for register file
}
