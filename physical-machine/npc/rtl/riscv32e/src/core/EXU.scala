package rtl.riscv32e.core

import chisel3._
import chisel3.util._
import rtl.riscv32e.core.ConFlags
import rtl.riscv32e.core.{EXBus, IDBus}

class EXU extends Module {
  import ConFlags._
  val io = IO(
    new Bundle {
      val idBus = Flipped(Decoupled(new IDBus))
      val exBus = Decoupled(new EXBus)
    }
  )

  io.idBus.ready := io.exBus.ready
  io.exBus.valid := io.idBus.valid
  val in = io.idBus.bits
  val out = io.exBus.bits

  out.conSignals := in.conSignals
  out.rs2data := in.rs2data
  out.pc := in.pc
  out.rd := in.rd
  out.csrAddr := in.csrAddr

  // ALU operation
  val operand_a = Mux(in.conSignals.data1Con, in.pc, in.rs1data)
  val operand_b = Mux(in.conSignals.data2Con, in.imm, in.rs2data)
  out.aluResult := MuxLookup(in.conSignals.aluCon, 0.U)(
    Seq(
      ALU_ADD.U(4.W) -> (operand_a + operand_b),
      ALU_SUB.U(4.W) -> (operand_a - operand_b),
      ALU_AND.U(4.W) -> (operand_a & operand_b),
      ALU_OR.U(4.W) -> (operand_a | operand_b),
      ALU_XOR.U(4.W) -> (operand_a ^ operand_b),
      ALU_SLL.U(4.W) -> (operand_a << operand_b(4, 0)),
      ALU_SRL.U(4.W) -> (operand_a >> operand_b(4, 0)),
      ALU_SRA.U(4.W) -> (operand_a.asSInt >> operand_b(4, 0)).asUInt,
      ALU_SLT.U(4.W) -> Mux(operand_a.asSInt < operand_b.asSInt, 1.U, 0.U),
      ALU_SLTU.U(4.W) -> Mux(operand_a < operand_b, 1.U, 0.U),
      ALU_LUI.U(4.W) -> operand_b,
      ALU_EQ.U(4.W) -> Mux(operand_a === operand_b, 1.U, 0.U)
    )
  )

  // PC Offset
  out.pcOffset := in.pc + in.imm

  // CSR Write Data
  val zimmE = Cat(Fill(27, 0.U), in.zimm)
  val data = Mux(in.conSignals.csrDataSel, in.rs1data, zimmE)
  out.csrWdata := Mux1H(
    Seq(
      in.conSignals.csrFunctSel(0) -> (in.csrdata & (~data)),
      in.conSignals.csrFunctSel(1) -> (in.csrdata | data),
      in.conSignals.csrFunctSel(2) -> data
    )
  )
}
