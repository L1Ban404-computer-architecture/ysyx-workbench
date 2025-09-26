package core

import chisel3._
import chisel3.util._

class Execute extends Module {
  import AluOp._
  val io = IO(
    new Bundle {
      val alu_op     = Input(UInt(4.W))
      val operand_a  = Input(UInt(32.W))
      val operand_b  = Input(UInt(32.W))
      val alu_result = Output(UInt(32.W))
    }
  )
  io.alu_result := MuxLookup(io.alu_op, 0.U)(
    Seq(
      ALU_ADD  -> (io.operand_a + io.operand_b),                            // ADD
      ALU_SUB  -> (io.operand_a - io.operand_b),                            // SUB
      ALU_AND  -> (io.operand_a & io.operand_b),                            // AND
      ALU_OR   -> (io.operand_a | io.operand_b),                            // OR
      ALU_XOR  -> (io.operand_a ^ io.operand_b),                            // XOR
      ALU_SLL  -> (io.operand_a << io.operand_b(4, 0)),                     // SLL
      ALU_SRL  -> (io.operand_a >> io.operand_b(4, 0)),                     // SRL
      ALU_SRA  -> (io.operand_a.asSInt >> io.operand_b(4, 0)).asUInt,       // SRA
      ALU_SLT  -> Mux(io.operand_a.asSInt < io.operand_b.asSInt, 1.U, 0.U), // SLT
      ALU_SLTU -> Mux(io.operand_a < io.operand_b, 1.U, 0.U)                // SLTU
    )
  )

}
