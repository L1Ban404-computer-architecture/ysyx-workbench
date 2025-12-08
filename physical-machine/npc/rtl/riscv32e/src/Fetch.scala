package rtl.riscv32e

import chisel3._
import chisel3.util._

class Fetch extends Module {
  val io = IO(new Bundle {
    val pc        = Flipped(Decoupled(new PcBus))
    val instFetch = Decoupled(new InstFetchBus)
    val pcout     = Output(UInt(32.W))
    val instin    = Input(UInt(32.W))
  })

  // For the time being, think instFetch always works
  io.pc.ready        := true.B
  io.instFetch.valid := true.B

  // val instReadBox = Module(new InstReadBox)
  // instReadBox.io.ren     := !reset.asBool
  // instReadBox.io.pc      := io.pc.bits.pc
  // io.instFetch.bits.inst := instReadBox.io.inst
  io.pcout               := io.pc.bits.pc
  io.instFetch.bits.inst := io.instin

  io.instFetch.bits.pc := io.pc.bits.pc
}
