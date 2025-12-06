package rtl.riscv32e

import chisel3._
import chisel3.util._

class Fetch extends Module {
  val io = IO(new Bundle {
    val pc        = Input(UInt(32.W))
    val instFetch = Decoupled(new InstFetchBus)
  })

  // For the time being, think instFetch always works
  io.instFetch.valid := true.B

  val instReadBox = Module(new InstReadBox)
  instReadBox.io.ren     := !reset.asBool
  instReadBox.io.pc      := io.pc
  io.instFetch.bits.inst := instReadBox.io.inst

  io.instFetch.bits.pc := io.pc
}
