package rtl.riscv32e

import chisel3._
import chisel3.util._

class Fetch extends Module {
  val io = IO(new Bundle {
    val pc        = Flipped(Decoupled(new PcBus))
    val instFetch = Decoupled(new InstFetchBus)
  })
  io.pc.ready := true.B

  val instReadBox = Module(new InstReadBox)
  instReadBox.io.clock   := this.clock
  instReadBox.io.reset   := this.reset.asBool
  instReadBox.io.pc      := io.pc.bits.pc
  instReadBox.io.pcValid := io.pc.valid
  io.instFetch.bits.inst := instReadBox.io.inst
  io.instFetch.valid     := instReadBox.io.instValid

  io.instFetch.bits.pc := io.pc.bits.pc
}
