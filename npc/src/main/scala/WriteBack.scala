package core

import chisel3._
import chisel3.util._

class WriteBack extends Module {
  val io   = IO(
    new Bundle {
      val mem_rdata  = Input(UInt(32.W))  // data read from memory
      val alu_result = Input(UInt(32.W))  // result from ALU
      val reg_wen    = Input(Bool())      // write enable for register file
      val reg_sel    = Input(Bool())      // reg selection for load
      val pc_sel     = Input(Bool())      // pc selection for branch/jump
      val rs1        = Input(UInt(5.W))   // source register 1
      val rs2        = Input(UInt(5.W))   // source register 2
      val rd         = Input(UInt(5.W))   // destination register
      val pc         = Output(UInt(32.W)) // pc register
      val rsc1       = Output(UInt(32.W)) // value of source register 1
      val rsc2       = Output(UInt(32.W)) // value of source register 2
    }
  )
  // Registers initialization
  val regs = RegInit(VecInit(Seq.fill(32)(0.U(32.W))))
  // Registers read
  io.rsc1 := Mux(io.rs1 === 0.U, 0.U, regs(io.rs1))
  io.rsc2 := Mux(io.rs2 === 0.U, 0.U, regs(io.rs2))
  // Registers write
  when(io.reg_wen) {
    regs(io.rd) := Mux(io.reg_sel, io.mem_rdata, io.alu_result)
  }
  // PC update logic
  val pcReg = RegInit(0.U(32.W))
  pcReg   := Mux(io.pc_sel, io.alu_result, pcReg + 4.U)
  io.pc   := pcReg
}
