package main.scala

import chisel3._

class Execute extends Module {
  val io = IO(
    new Bundle {
      val alu_op     = Input(UInt(4.W))
      val operand_a  = Input(UInt(32.W))
      val operand_b  = Input(UInt(32.W))
      val alu_result = Output(UInt(32.W))
    }
  )
  io.alu_result := MuxLookup(
    io.alu_op,
    0.U,
    Array(
      "b0000".U -> (io.operand_a + io.operand_b),                               // ADD
      "b0001".U -> (io.operand_a - io.operand_b),                               // SUB
      "b0010".U -> (io.operand_a & io.operand_b),                               // AND
      "b0011".U -> (io.operand_a | io.operand_b),                               // OR
      "b0100".U -> (io.operand_a ^ io.operand_b),                               // XOR
      "b0101".U -> (io.operand_a << io.operand_b(4, 0)),                        // SLL
      "b0110".U -> (io.operand_a >> io.operand_b(4, 0)),                        // SRL
      "b0111".U -> (io.operand_a.asSInt() >> io.operand_b(4, 0)).asUInt(),      // SRA
      "b1000".U -> Mux(io.operand_a < io.operand_b, 1.U, 0.U),                  // SLT
      "b1001".U -> Mux(io.operand_a.asSInt() < io.operand_b.asSInt(), 1.U, 0.U) // SLTU
    )
  )
}
