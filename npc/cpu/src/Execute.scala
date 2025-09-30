package core

import chisel3._
import chisel3.util._

class Execute extends Module {
  import AluOp._
  val io           = IO(
    new Bundle {
      val aluConBus = Input(new AluConBus)  // ALU control signals
      val pcConBus  = Output(new PcConBus)  // PC control signals
      val resultBus = Output(new ResultBus) // Write-back data bus
    }
  )
  val operand_a    = Mux(io.aluConBus.data1_sel, 0.U, io.aluConBus.src1)
  val operand_b    = Mux(io.aluConBus.data2_sel, io.aluConBus.imm, io.aluConBus.src2)
  // ALU operation
  val alu_result   = MuxLookup(io.aluConBus.alu_op, 0.U)(
    Seq(
      ALU_ADD  -> (operand_a + operand_b),                            // ADD
      ALU_SUB  -> (operand_a - operand_b),                            // SUB
      ALU_AND  -> (operand_a & operand_b),                            // AND
      ALU_OR   -> (operand_a | operand_b),                            // OR
      ALU_XOR  -> (operand_a ^ operand_b),                            // XOR
      ALU_SLL  -> (operand_a << operand_b(4, 0)),                     // SLL
      ALU_SRL  -> (operand_a >> operand_b(4, 0)),                     // SRL
      ALU_SRA  -> (operand_a.asSInt >> operand_b(4, 0)).asUInt,       // SRA
      ALU_SLT  -> Mux(operand_a.asSInt < operand_b.asSInt, 1.U, 0.U), // SLT
      ALU_SLTU -> Mux(operand_a < operand_b, 1.U, 0.U)                // SLTU
    )
  )
  val pc_offset    = io.aluConBus.pc + io.aluConBus.imm
  // PC control logic
  val branch_taken = ~alu_result(0);
  io.pcConBus.pc_sel       := MuxLookup(io.aluConBus.jump_branch, 0.U)(
    Seq(
      1.U -> branch_taken, // branch
      2.U -> 2.U,          // jalr
      3.U -> 1.U           // jal
    )
  )
  io.pcConBus.pc_alu       := alu_result
  io.pcConBus.pc_offset    := pc_offset
  // Write-back data bus
  io.resultBus.auipcResult := pc_offset
  io.resultBus.aluResult   := alu_result
}
