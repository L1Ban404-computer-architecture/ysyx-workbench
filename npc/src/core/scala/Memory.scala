package core

import chisel3._
import chisel3.util._

class Memory extends Module {
  val io = IO(
    new Bundle {
      val wen           = Input(Bool())
      val byte_sel      = Input(UInt(2.W))
      val addr          = Input(UInt(32.W))
      val addr_inst     = Input(UInt(32.W))
      val wdata         = Input(UInt(32.W))
      val rdata         = Output(UInt(32.W))
      val inst          = Output(UInt(32.W))
      // for cpp interface
      val wen_cpp       = Output(Bool())
      val byte_sel_cpp  = Output(UInt(2.W))
      val addr_cpp      = Output(UInt(32.W))
      val addr_inst_cpp = Output(UInt(32.W))
      val wdata_cpp     = Output(UInt(32.W))
      val rdata_cpp     = Input(UInt(32.W))
      val inst_cpp      = Input(UInt(32.W))
    }
  )
  io.wen_cpp := io.wen
  io.byte_sel_cpp  := io.byte_sel
  io.addr_cpp      := io.addr
  io.addr_inst_cpp := io.addr_inst
  io.wdata_cpp     := io.wdata
  io.rdata         := io.rdata_cpp
  io.inst          := io.inst_cpp
}
