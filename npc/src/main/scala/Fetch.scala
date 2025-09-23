package main.scala

import chisel3._

class Fetch extends Module {
  val io = IO(new Bundle {
    val pc          = Input(UInt(32.W))
    val mem_addr1   = Output(UInt(32.W))
    val data_addr1  = Input(UInt(32.W))
    val instruction = Output(UInt(32.W))
  })
  io.mem_addr1 := io.pc
  io.instruction := io.data_addr1
}
