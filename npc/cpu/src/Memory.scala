package core

import chisel3._
import chisel3.util._

class MemReadBox  extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val byte_sel = Input(UInt(2.W))
    val sign_sel = Input(Bool())
    val addr     = Input(UInt(32.W))
    val rdata    = Output(UInt(32.W))
  })
  addResource("MemReadBox.v")
}
class MemWriteBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val clk      = Input(Clock())
    val wen      = Input(Bool())
    val byte_sel = Input(UInt(2.W))
    val addr     = Input(UInt(32.W))
    val wdata    = Input(UInt(32.W))
  })
  addResource("MemWriteBox.v")
}

class Memory extends Module {
  val io          = IO(
    new Bundle {
      val memConBus = Input(new MemConBus) // Memory control bus to Memory stage
      val resultBus = Input(new ResultBus)
      val rdata     = Output(UInt(32.W))   // Data read from memory
    }
  )
  val memReadBox  = Module(new MemReadBox)
  val memWriteBox = Module(new MemWriteBox)
  memReadBox.io.byte_sel := io.memConBus.byte_sel
  memReadBox.io.sign_sel := io.memConBus.sign_sel
  memReadBox.io.addr     := io.resultBus.aluResult
  io.rdata               := memReadBox.io.rdata

  memWriteBox.io.clk      := this.clock
  memWriteBox.io.wen      := io.memConBus.mem_wen
  memWriteBox.io.byte_sel := io.memConBus.byte_sel
  memWriteBox.io.addr     := io.resultBus.aluResult
  memWriteBox.io.wdata    := io.memConBus.wdata
}
