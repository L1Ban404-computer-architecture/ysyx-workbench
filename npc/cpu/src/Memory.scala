package core

import chisel3._
import chisel3.util._

class MemReadBox  extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val byte_sel  = Input(UInt(2.W))
    val sign_sel  = Input(Bool())
    val addr_inst = Input(UInt(32.W))
    val inst      = Output(UInt(32.W))
    val addr      = Input(UInt(32.W))
    val rdata     = Output(UInt(32.W))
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
      val wen       = Input(Bool())
      val byte_sel  = Input(UInt(2.W))
      val addr      = Input(UInt(32.W))
      val addr_inst = Input(UInt(32.W))
      val wdata     = Input(UInt(32.W))
      val rdata     = Output(UInt(32.W))
      val inst      = Output(UInt(32.W))
      val sign_sel  = Input(Bool())
    }
  )
  val memReadBox  = Module(new MemReadBox)
  val memWriteBox = Module(new MemWriteBox)
  memReadBox.io.byte_sel  := io.byte_sel
  memReadBox.io.sign_sel  := io.sign_sel
  memReadBox.io.addr_inst := io.addr_inst
  io.inst                 := memReadBox.io.inst
  memReadBox.io.addr      := io.addr
  io.rdata                := memReadBox.io.rdata
  memWriteBox.io.clk      := this.clock
  memWriteBox.io.wen      := io.wen
  memWriteBox.io.byte_sel := io.byte_sel
  memWriteBox.io.addr     := io.addr
  memWriteBox.io.wdata    := io.wdata
}
