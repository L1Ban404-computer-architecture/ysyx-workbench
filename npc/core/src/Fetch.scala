package core

import chisel3._
import chisel3.util._

class Fetch extends Module {
  val io = IO(new Bundle {
    val pc          = Input(UInt(32.W))
    val addr_inst   = Output(UInt(32.W))
    val data_addr1  = Input(UInt(32.W))
    val instruction = Output(UInt(32.W))
  })
  io.addr_inst := io.pc
  io.instruction := io.data_addr1
}
