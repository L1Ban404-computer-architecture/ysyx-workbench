package rtl.riscv32e

import chisel3._
import chisel3.util._

class IFU extends Module {
  val io = IO(new Bundle {
    val pc    = Flipped(Decoupled(new PCBus))
    val ifBus = Decoupled(new IFBus)
  })
  io.pc.ready := true.B

  val instReadBox = Module(new InstReadBox)
  instReadBox.io.clock   := this.clock
  instReadBox.io.reset   := this.reset.asBool
  instReadBox.io.pc      := io.pc.bits.pc
  instReadBox.io.pcValid := io.pc.valid
  io.ifBus.bits.inst     := instReadBox.io.inst
  io.ifBus.valid         := instReadBox.io.instValid

  io.ifBus.bits.pc := io.pc.bits.pc
}
