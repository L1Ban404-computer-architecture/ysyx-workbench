package rtl.riscv32e.Unit

import chisel3._
import chisel3.util._

class Execute extends Module {
  import ConFlags._
  val io        = IO(
    new Bundle {
      val conSignals = Input(new ConSignals)
      val pc         = Input(UInt(32.W))
      val imm        = Input(UInt(32.W))
      val rs1data    = Input(UInt(32.W))
      val rs2data    = Input(UInt(32.W))
      val csrdata    = Input(UInt(32.W))
      val zimm       = Input(UInt(5.W))
      val aluResult  = Output(UInt(32.W))
      val pcOffset   = Output(UInt(32.W))
      val csrWdata   = Output(UInt(32.W))
    }
  )
  // ALU operand selection
  val operand_a = Mux(io.conSignals.data1Con, 0.U, io.rs1data)
  val operand_b = Mux(io.conSignals.data2Con, io.imm, io.rs2data)

  // ALU operation
  io.aluResult := MuxLookup(io.conSignals.aluCon, 0.U)(
    Seq(
      ALU_ADD.U(4.W)  -> (operand_a + operand_b),
      ALU_SUB.U(4.W)  -> (operand_a - operand_b),
      ALU_AND.U(4.W)  -> (operand_a & operand_b),
      ALU_OR.U(4.W)   -> (operand_a | operand_b),
      ALU_XOR.U(4.W)  -> (operand_a ^ operand_b),
      ALU_SLL.U(4.W)  -> (operand_a << operand_b(4, 0)),
      ALU_SRL.U(4.W)  -> (operand_a >> operand_b(4, 0)),
      ALU_SRA.U(4.W)  -> (operand_a.asSInt >> operand_b(4, 0)).asUInt,
      ALU_SLT.U(4.W)  -> Mux(operand_a.asSInt < operand_b.asSInt, 1.U, 0.U),
      ALU_SLTU.U(4.W) -> Mux(operand_a < operand_b, 1.U, 0.U),
      ALU_EQ.U(4.W)   -> Mux(operand_a === operand_b, 1.U, 0.U)
    )
  )

  // PC Offset
  io.pcOffset := io.pc + io.imm

  // CSR Write Data
  val csrExec = Module(new CsrExecute)
  csrExec.io.oldCsr     := io.csrdata
  csrExec.io.zimm       := io.zimm
  csrExec.io.rs1data    := io.rs1data
  csrExec.io.conSignals := io.conSignals
  io.csrWdata           := csrExec.io.newCsr
}

class CsrExecute extends Module {
  val io     = IO(new Bundle {
    val oldCsr     = Input(UInt(32.W))
    val zimm       = Input(UInt(5.W))
    val rs1data    = Input(UInt(32.W))
    val conSignals = Input(new ConSignals)
    val newCsr     = Output(UInt(32.W))
  })
  val zimmSE = Cat(Fill(27, 0.U), io.zimm)
  val data   = Mux(io.conSignals.csrDataSel, io.rs1data, zimmSE)
  io.newCsr := Mux1H(
    Seq(
      io.conSignals.csrFunctSel(0) -> (io.oldCsr & (~data)),
      io.conSignals.csrFunctSel(1) -> (io.oldCsr | data),
      io.conSignals.csrFunctSel(2) -> data
    )
  )
}
