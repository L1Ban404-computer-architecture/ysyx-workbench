package rtl.riscv32e

import chisel3._
import chisel3.util._

class IFU extends Module {
  val io = IO(new Bundle {
    val regPcBus = Flipped(Decoupled(new PCBus))
    val ifInstBus = Decoupled(new InstBus)
  })
  // Instantiate memory read box AXI4-Lite
  val instMemBox = Module(new InstMemBox)
  instMemBox.io.clock := this.clock
  instMemBox.io.reset := this.reset.asBool
  // Read address channel
  instMemBox.io.araddr := io.regPcBus.bits.pc
  instMemBox.io.arvalid := io.regPcBus.valid
  io.regPcBus.ready := instMemBox.io.arready
  // Read data channel(ignore rresp)
  // instMemBox.io.rready := io.ifInstBus.ready
  instMemBox.io.rready := true.B
  io.ifInstBus.valid := instMemBox.io.rvalid
  io.ifInstBus.bits.inst := instMemBox.io.rdata
}
