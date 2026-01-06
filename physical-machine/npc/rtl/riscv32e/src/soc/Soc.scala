package rtl.riscv32e.soc

import chisel3._
import chisel3.util._
import rtl.riscv32e.core.Core

class Soc extends Module {
  val core = Module(new Core)
  val busArbiter = Module(new BusArbiter(2, 1, Seq(Seq((0x00000000L, 0xffffffffL)))))
  val memBox = Module(new MemBox)
  memBox.io.clock := clock
  memBox.io.reset := reset.asBool

  busArbiter.io.masters(0) <> core.io.instMemBus
  busArbiter.io.masters(1) <> core.io.dataMemBus
  busArbiter.io.slaves(0) <> memBox.io.bus
}
