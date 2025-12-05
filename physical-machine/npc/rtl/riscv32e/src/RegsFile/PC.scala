package rtl.riscv32e.RegsFile

import chisel3._
import chisel3.util._
import rtl.riscv32e.Unit.WriteBackMes

class PcUpdateBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val clock = Input(Clock())
    val pc    = Input(UInt(32.W))
  })
  addResource("PcUpdateBox.v")
}

class PcMes  extends Bundle {
  val pc = Output(UInt(32.W))
}
class PCFile extends Module {
  val io    = IO(new Bundle {
    val in  = Flipped(Decoupled(new WriteBackMes))
    val out = Decoupled(new PcMes)
  })
  val pcReg = RegInit("h80000000".U(32.W))
  pcReg          := Mux(io.in.valid, io.in.bits.dnpc, pcReg)
  io.in.ready    := true.B
  io.out.bits.pc := pcReg
  io.out.valid   := true.B
}
