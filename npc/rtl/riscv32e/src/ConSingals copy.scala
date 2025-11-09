package rtl.riscv32e.ConS

import chisel3._
import chisel3.util._
import chisel3.util.experimental.decode._

object ConSignals extends Enumeration {
  val IMM_SEL, DATA1_SEL, DATA2_SEL, ALU_SEL, PC_SEL, BRANCH_NOT, MEM_WEN, MEM_REN, BYTE_SEL, SIGN_SEL, REG_WEN,
    REG_SEL, INVALID_INST = Value
  val NR_SIGNALS = Value // 自动是 13
}
object Imm        extends Enumeration {
  val I, S, B, U, J, DC = Value
  val NR                = DC
}
object Data1      extends Enumeration {
  val RS1, ZERO, DC = Value
  val NR            = DC
}
object Data2      extends Enumeration {
  val RS2, IMM, DC = Value
  val NR           = DC
}
object Alu        extends Enumeration {
  val ADD, SUB, SLT, SLTU, EQ, AND, OR, XOR, SLL, SRL, SRA, DC = Value
  val NR                                                       = DC
}
object Pc         extends Enumeration {
  val PLUS4, OFFSET_B, ALU, OFFSET_J, DC = Value
  val NR                                 = DC
}
object BranchNot  extends Enumeration {
  val PLUS4, OFFSET_B, ALU, OFFSET_J, DC = Value
  val NR                                 = DC
}
object Byte       extends Enumeration {
  val B, H, W, DC = Value
  val NR          = DC
}
object Sign       extends Enumeration {
  val U, S, DC = Value
  val NR       = DC
}
object Reg        extends Enumeration {
  val ALU, MEM, PC4, AUIPC, DC = Value
  val NR                       = DC
}

class ConBundle extends Bundle {
  val immSel      = UInt(Imm.NR.id.W)
  val data1Sel    = UInt(Data1.NR.id.W)
  val data2Sel    = UInt(Data2.NR.id.W)
  val aluSel      = UInt(Alu.NR.id.W)
  val pcSel       = UInt(Pc.NR.id.W)
  val branchNot   = UInt()
  val memWen      = UInt()
  val memRen      = UInt()
  val byteSel     = UInt(2.W)
  val signSel     = UInt()
  val regWen      = UInt()
  val regSel      = UInt(2.W)
  val invalidInst = UInt()
}
