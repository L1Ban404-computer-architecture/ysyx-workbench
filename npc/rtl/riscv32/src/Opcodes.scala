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
  // Default to invalid instruction, should only be used in testing
  override def default: BitPat = ConPatterns(invalidInst = "b1").combined

  def genTable(instPat: InstructionPattern): BitPat =
    instPat.decoderEntry.conPat.combined
}

class ConSignals extends Bundle {
  val immCon      = UInt(3.W)
  val data1Con    = Bool()
  val data2Con    = Bool()
  val aluCon      = UInt(4.W)
  val pcCon       = UInt(2.W)
  val memWen      = Bool()
  val memRen      = Bool()
  val byteCon     = UInt(2.W)
  val signCon     = Bool()
  val regWen      = Bool()
  val regCon      = UInt(2.W)
  val invalidInst = Bool()
}

import ConFlags._
case class ConPatterns(
  immCon:   String = IMM_I,
  data1Con: String = DATA1_RS1,
  data2Con: String = DATA2_RS2,
  aluCon:   String = ALU_ADD,
  pcCon:    String = PC_PLUS4,
  memWen:   String = "b0",
  memRen:   String = "b0",
  byteCon:  String = "b??", // Only for load/store instructions
  signCon:  String = "b?",  // Only for load instructions
  regWen:   String = "b1",
  regCon:   String = RC_ALU,
  invalidInst: String = "b0") {
  val allFields: Seq[String] = Seq(
    immCon,
    data1Con,
    data2Con,
    aluCon,
    pcCon,
    memWen,
    memRen,
    byteCon,
    signCon,
    regWen,
    regCon,
    invalidInst
  )
  def combined:  BitPat      = allFields.map(BitPat(_)).reduce(_ ## _)
}

case class DecoderEntry(
  name:    String,
  instPat: String,
  conPat:  ConPatterns)

object DecoderTable {
  import ConFlags._
  val table: Seq[DecoderEntry] = Seq(
    DecoderEntry(
      "add",
      "b0000000_?????_?????_000_?????_0110011",
      ConPatterns(
        immCon = IMM_R,
        invalidInst = "b0"
      )
    ),
    DecoderEntry(
      "addi",
      "b???????_?????_?????_000_?????_0010011",
      ConPatterns(
        data2Con = DATA2_IMM,
        invalidInst = "b0"
      )
    ),
    DecoderEntry(
      "lui",
      "b???????_?????_?????_???_?????_0110111",
      ConPatterns(
        immCon = IMM_U,
        data1Con = DATA1_ZERO,
        data2Con = DATA2_IMM,
        invalidInst = "b0"
      )
    ),
    DecoderEntry(
      "lw",
      "b???????_?????_?????_010_?????_0000011",
      ConPatterns(
        data2Con = DATA2_IMM,
        regCon = RC_MEM,
        memRen = "b1",
        byteCon = BY_W,
        invalidInst = "b0"
      )
    ),
    DecoderEntry(
      "lbu",
      "b???????_?????_?????_100_?????_0000011",
      ConPatterns(
        data2Con = DATA2_IMM,
        regCon = RC_MEM,
        memRen = "b1",
        byteCon = BY_B,
        signCon = SG_U,
        invalidInst = "b0"
      )
    ),
    DecoderEntry(
      "sw",
      "b???????_?????_?????_010_?????_0100011",
      ConPatterns(
        immCon = IMM_S,
        data2Con = DATA2_IMM,
        regWen = "b0",
        memWen = "b1",
        byteCon = BY_W,
        regCon = "b??",
        invalidInst = "b0"
      )
    ),
    DecoderEntry(
      "sb",
      "b???????_?????_?????_000_?????_0100011",
      ConPatterns(
        immCon = IMM_S,
        data2Con = DATA2_IMM,
        regWen = "b0",
        memWen = "b1",
        byteCon = BY_B,
        regCon = "b??",
        invalidInst = "b0"
      )
    ),
    DecoderEntry(
      "jalr",
      "b???????_?????_?????_000_?????_1100111",
      ConPatterns(
        data2Con = DATA2_IMM,
        pcCon = PC_ALU,
        regCon = RC_PC4,
        invalidInst = "b0"
      )
    ),
    DecoderEntry(
      "auipc",
      "b???????_?????_?????_???_?????_0010111",
      ConPatterns(
        immCon = IMM_U,
        data1Con = "b?",
        data2Con = "b?",
        aluCon = "b????",
        pcCon = "b??",
        regCon = RC_AUIPC,
        invalidInst = "b0"
      )
    ),
    DecoderEntry(
      "ebreak",
      "b0000000_00001_00000_000_00000_1110011",
      ConPatterns(
        regWen = "b0",
        invalidInst = "b0"
      )
    )
  )

  val instructionPatterns: Seq[InstructionPattern] = {
    DecoderTable.table.map { entry =>
      InstructionPattern(entry)
    }
  }
}
