package core

import chisel3._
import chisel3.util._
import chisel3.util.experimental.decode._

object ConFlags {
  // ImmCon
  val IMM_I      = "b000"
  val IMM_S      = "b001"
  val IMM_B      = "b010"
  val IMM_U      = "b011"
  val IMM_J      = "b100"
  val IMM_R      = "b???"
  // Data1Con
  val DATA1_RS1  = "b0"
  val DATA1_ZERO = "b1"
  // Data2Con
  val DATA2_RS2  = "b0"
  val DATA2_IMM  = "b1"
  // AluCon
  val ALU_ADD    = "b0000"
  val ALU_SUB    = "b0001"
  val ALU_AND    = "b0010"
  val ALU_OR     = "b0011"
  val ALU_XOR    = "b0100"
  val ALU_SLL    = "b0101"
  val ALU_SRL    = "b0110"
  val ALU_SRA    = "b0111"
  val ALU_SLT    = "b1000"
  val ALU_SLTU   = "b1001"
  // pcCon
  val PC_PLUS4   = "b00"
  val PC_OFFSET  = "b01"
  val PC_ALU     = "b10"
  // ByteCon
  val BY_B       = "b00"
  val BY_H       = "b01"
  val BY_W       = "b10"
  // SignCon
  val SG_U       = "b0"
  val SG_S       = "b1"
  // RegCon
  val RC_ALU     = "b00"
  val RC_MEM     = "b01"
  val RC_PC4     = "b10"
  val RC_AUIPC   = "b11"
}

case class InstructionPattern(
  val decoderEntry: DecoderEntry)
    extends DecodePattern {
  def bitPat: BitPat = BitPat(decoderEntry.instPat)
}

object DecoderEntryField extends DecodeField[InstructionPattern, ConSignals] {
  def name       = "DecoderEntry"
  def chiselType = new ConSignals()
  def genTable(instPat: InstructionPattern): BitPat =
    instPat.decoderEntry.conPat.combined
}

class ConSignals extends Bundle {
  val immCon   = UInt(3.W)
  val data1Con = Bool()
  val data2Con = Bool()
  val aluCon   = UInt(4.W)
  val pcCon    = UInt(2.W)
  val memWen   = Bool()
  val byteCon  = UInt(2.W)
  val signCon  = Bool()
  val regWen   = Bool()
  val regCon   = UInt(2.W)
}

object BitExpand {
  def zero(width:     Int): String = "b" + "0" * width
  def one(width:      Int): String = "b" + "1" * width
  def dontCare(width: Int): String = "b" + "?" * width
}
case class ConPatterns(
  immCon:   String = BitExpand.zero(3),
  data1Con: String = BitExpand.zero(1),
  data2Con: String = BitExpand.zero(1),
  aluCon:   String = BitExpand.zero(4),
  pcCon:    String = BitExpand.zero(2),
  memWen:   String = BitExpand.zero(1),
  byteCon:  String = BitExpand.dontCare(2), // Only for load/store instructions
  signCon:  String = BitExpand.dontCare(1), // Only for load instructions
  regWen:   String = BitExpand.zero(1),
  regCon: String = BitExpand.zero(2)) {
  val allFields: Seq[String] = Seq(
    immCon,
    data1Con,
    data2Con,
    aluCon,
    pcCon,
    memWen,
    byteCon,
    signCon,
    regWen,
    regCon
  )
  def combined:  BitPat      = allFields.map(BitPat(_)).reduce(_ ## _)
}

case class DecoderEntry(
  name:    String,
  instPat: String,
  conPat:  ConPatterns)

object DecoderTable {
  import ConFlags._
  val table:               Seq[DecoderEntry]       = Seq(
    DecoderEntry(
      "add",
      "b0000000_?????_?????_000_?????_0110011",
      ConPatterns(
        immCon = IMM_R,
        data1Con = DATA1_RS1,
        data2Con = DATA2_RS2,
        aluCon = ALU_ADD,
        regWen = "b1",
        regCon = RC_ALU
      )
    ),
    DecoderEntry(
      "addi",
      "b???????_?????_?????_000_?????_0010011",
      ConPatterns(
        immCon = IMM_I,
        data1Con = DATA1_RS1,
        data2Con = DATA2_IMM,
        aluCon = ALU_ADD,
        regWen = "b1",
        regCon = RC_ALU
      )
    ),
    DecoderEntry(
      "lui",
      "b???????_?????_?????_???_?????_0110111",
      ConPatterns(
        immCon = IMM_U,
        data1Con = DATA1_ZERO,
        data2Con = DATA2_IMM,
        aluCon = ALU_ADD,
        regWen = "b1",
        regCon = RC_ALU
      )
    ),
    DecoderEntry(
      "lw",
      "b???????_?????_?????_010_?????_0000011",
      ConPatterns(
        immCon = IMM_I,
        data1Con = DATA1_RS1,
        data2Con = DATA2_IMM,
        aluCon = ALU_ADD,
        regWen = "b1",
        regCon = RC_MEM,
        byteCon = BY_W
      )
    ),
    DecoderEntry(
      "lbu",
      "b???????_?????_?????_100_?????_0000011",
      ConPatterns(
        immCon = IMM_I,
        data1Con = DATA1_RS1,
        data2Con = DATA2_IMM,
        aluCon = ALU_ADD,
        regWen = "b1",
        regCon = RC_MEM,
        byteCon = BY_B,
        signCon = SG_U
      )
    ),
    DecoderEntry(
      "sw",
      "b???????_?????_?????_010_?????_0100011",
      ConPatterns(
        immCon = IMM_S,
        data1Con = DATA1_RS1,
        data2Con = DATA2_IMM,
        aluCon = ALU_ADD,
        memWen = "b1",
        byteCon = BY_W,
        regCon = BitExpand.dontCare(2)
      )
    ),
    DecoderEntry(
      "sb",
      "b???????_?????_?????_000_?????_0100011",
      ConPatterns(
        immCon = IMM_S,
        data1Con = DATA1_RS1,
        data2Con = DATA2_IMM,
        aluCon = ALU_ADD,
        memWen = "b1",
        byteCon = BY_B,
        regCon = BitExpand.dontCare(2)
      )
    ),
    DecoderEntry(
      "jalr",
      "b???????_?????_?????_000_?????_1100111",
      ConPatterns(
        immCon = IMM_I,
        data1Con = DATA1_RS1,
        data2Con = DATA2_IMM,
        aluCon = ALU_ADD,
        pcCon = PC_ALU,
        regWen = "b1",
        regCon = RC_PC4
      )
    ),
    DecoderEntry(
      "break",
      "b0000000_00001_00000_000_00000_1110011",
      ConPatterns()
    )
  )
  val instructionPatterns: Seq[InstructionPattern] = {
    DecoderTable.table.map { entry =>
      InstructionPattern(entry)
    }
  }
}

// package core

// import chisel3._

// class Imms extends Bundle {
//   val I = UInt(32.W)
//   val S = UInt(32.W)
//   val B = UInt(32.W)
//   val U = UInt(32.W)
//   val J = UInt(32.W)
// }

// object Opcodes {
//   val OP_LUI      = "b0110111".U(7.W)
//   val OP_AUIPC    = "b0010111".U(7.W)
//   val OP_JAL      = "b1101111".U(7.W)
//   val OP_JALR     = "b1100111".U(7.W)
//   val OP_BRANCH   = "b1100011".U(7.W)
//   val OP_LOAD     = "b0000011".U(7.W)
//   val OP_STORE    = "b0100011".U(7.W)
//   val OP_OP_IMM   = "b0010011".U(7.W)
//   val OP_OP       = "b0110011".U(7.W)
//   val OP_MISC_MEM = "b0001111".U(7.W)
//   val OP_SYSTEM   = "b1110011".U(7.W)
// }

// object Funct3 {
//   val F3_ADD_SUB = "b000".U(3.W)
//   val F3_SLL     = "b001".U(3.W)
//   val F3_SLT     = "b010".U(3.W)
//   val F3_SLTU    = "b011".U(3.W)
//   val F3_XOR     = "b100".U(3.W)
//   val F3_SRL_SRA = "b101".U(3.W)
//   val F3_OR      = "b110".U(3.W)
//   val F3_AND     = "b111".U(3.W)

//   val F3_BEQ  = "b000".U(3.W)
//   val F3_BNE  = "b001".U(3.W)
//   val F3_BLT  = "b100".U(3.W)
//   val F3_BGE  = "b101".U(3.W)
//   val F3_BLTU = "b110".U(3.W)
//   val F3_BGEU = "b111".U(3.W)

//   val F3_LB_SB = "b000".U(3.W)
//   val F3_LH_SH = "b001".U(3.W)
//   val F3_LW_SW = "b010".U(3.W)
//   val F3_LBU   = "b100".U(3.W)
//   val F3_LHU   = "b101".U(3.W)
// }

// object Funct7 {
//   val F7_ZERO = "b0000000".U(7.W)
//   val F7_SUB  = "b0100000".U(7.W)
//   val F7_SRA  = "b0100000".U(7.W)
//   val F7_SRAI = "b0100000".U(7.W)
// }

// object AluOp {
//   val ALU_ADD  = "b0000".U
//   val ALU_SUB  = "b0001".U
//   val ALU_AND  = "b0010".U
//   val ALU_OR   = "b0011".U
//   val ALU_XOR  = "b0100".U
//   val ALU_SLL  = "b0101".U
//   val ALU_SRL  = "b0110".U
//   val ALU_SRA  = "b0111".U
//   val ALU_SLT  = "b1000".U
//   val ALU_SLTU = "b1001".U
// }

// class PcConBus extends Bundle {
//   val pc_sel    = UInt(2.W)  // pc selection for branch/jump
//   val pc_offset = UInt(32.W) // target pc from pc + offset
//   val pc_alu    = UInt(32.W) // target pc from jalr
// }

// class InstBus extends Bundle {
//   val inst     = UInt(32.W) // instruction
//   val pc       = UInt(32.W) // current PC
//   val pc_plus4 = UInt(32.W) // current PC + 4
// }

// class AluConBus extends Bundle {
//   val alu_op      = UInt(4.W)  // ALU operation code
//   val data1_sel   = Bool()     // 0: from register1, 1: from zero
//   val data2_sel   = Bool()     // 0: from register2, 1: from immediate
//   val auipc       = Bool()     // is auipc instruction
//   val src1        = UInt(32.W) // source operand 1
//   val src2        = UInt(32.W) // source operand 2
//   val imm         = UInt(32.W) // immediate value
//   val pc          = UInt(32.W) // current PC
//   val jump_branch = UInt(2.W)  // is jump instruction
// }

// class MemConBus extends Bundle {
//   val mem_wen  = Bool()     // memory write enable
//   val wdata    = UInt(32.W) // data to write to memory
//   val byte_sel = UInt(2.W)  // byte selection for load/store
//   val sign_sel = Bool()     // sign extension for load
// }

// class RegBackBus extends Bundle {
//   val wen     = Bool()     // write enable for register file
//   val waddr   = UInt(32.W) // write address for register file
//   val reg_sel = UInt(2.W)  // Write-back control signal
//   val wdata   = UInt(32.W) // Write data for register file
// }

// class ResultBus extends Bundle {
//   val auipcResult = UInt(32.W) // AUIPC result
//   val aluResult   = UInt(32.W) // write enable for register file
// }
