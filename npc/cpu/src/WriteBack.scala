package core

import chisel3._
import chisel3.util._

class FinishBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val finish = Input(Bool())
    val ret    = Input(UInt(32.W))
  })
  addResource("FinishBox.v")
}

class WriteBack extends Module {
  val io      = IO(
    new Bundle {
      val mem_rdata  = Input(UInt(32.W))  // data read from memory
      val alu_result = Input(UInt(32.W))  // result from ALU
      val reg_wen    = Input(Bool())      // write enable for register file
      val reg_sel    = Input(UInt(2.W))   // 0: from ALU, 1: from memory, 2: from pc+4
      val pc_sel     = Input(Bool())      // pc selection for branch/jump
      val rs1        = Input(UInt(5.W))   // source register 1
      val rs2        = Input(UInt(5.W))   // source register 2
      val rd         = Input(UInt(5.W))   // destination register
      val pc         = Output(UInt(32.W)) // pc register
      val rsc1       = Output(UInt(32.W)) // value of source register 1
      val rsc2       = Output(UInt(32.W)) // value of source register 2
      val finish     = Input(Bool())      // high when the instruction is ebreak
    }
  )
  // PC update logic
  val pcReg   = RegInit("h80000000".U(32.W))
  val pc_alu  = Wire(UInt(32.W))
  val pc_plus = Wire(UInt(32.W))
  pc_alu  := Cat(io.alu_result(31, 2), 0.U(2.W))
  pc_plus := pcReg + 4.U(32.W);
  pcReg   := Mux(io.pc_sel, pc_alu, pc_plus)
  io.pc   := pcReg

  // Registers initialization
  val regs = RegInit(VecInit(Seq.fill(32)(0.U(32.W))))
  // Registers read
  io.rsc1          := Mux(io.rs1 === 0.U, 0.U, regs(io.rs1))
  io.rsc2          := Mux(io.rs2 === 0.U, 0.U, regs(io.rs2))
  // Registers write
  when(io.reg_wen) {
    regs(io.rd) := MuxLookup(io.reg_sel, io.alu_result)(
      Seq(
        1.U -> io.mem_rdata, // from memory
        2.U -> pc_plus       // from pc+4
      )
    )
  }
  // Finish signal handling
  val finBox = Module(new FinishBox)
  finBox.io.finish := io.finish
  finBox.io.ret    := regs(10) // a0 is x10
}
