package core

import chisel3._
import chisel3.util._

class MemReadBox  extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val byte_sel   = Input(UInt(2.W))
    val byte_sign  = Input(Bool())
    val inst_addr  = Input(UInt(32.W))
    val inst_data  = Output(UInt(32.W))
    val data_addr  = Input(UInt(32.W))
    val data_rdata = Output(UInt(32.W))
  })
  addResource("MemReadBox.v")
}
class MemWriteBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val clock      = Input(Clock())
    val mem_wen    = Input(Bool())
    val byte_sel   = Input(UInt(2.W))
    val data_addr  = Input(UInt(32.W))
    val data_wdata = Input(UInt(32.W))
  })
  addResource("MemWriteBox.v")
}

class Memory extends Module {
  val io          = IO(
    new Bundle {
      val wen       = Input(Bool())
      val byte_sel  = Input(UInt(2.W))
      val byte_sign = Input(Bool())
      val addr      = Input(UInt(32.W))
      val addr_inst = Input(UInt(32.W))
      val wdata     = Input(UInt(32.W))
      val rdata     = Output(UInt(32.W))
      val inst      = Output(UInt(32.W))
    }
  )
  val memReadBox  = Module(new MemReadBox)
  val memWriteBox = Module(new MemWriteBox)
  memReadBox.io.byte_sel    := io.byte_sel
  memReadBox.io.byte_sign   := io.byte_sign
  memReadBox.io.inst_addr   := io.addr_inst
  memReadBox.io.data_addr   := io.addr
  io.inst                   := memReadBox.io.inst_data
  io.rdata                  := memReadBox.io.data_rdata
  memWriteBox.io.clock      := this.clock
  memWriteBox.io.mem_wen    := io.wen
  memWriteBox.io.byte_sel   := io.byte_sel
  memWriteBox.io.data_addr  := io.addr
  memWriteBox.io.data_wdata := io.wdata
}
