package rtl.riscv32e.soc

import chisel3._
import chisel3.util._
import rtl.riscv32e.core.Core

class Soc extends Module {
  val core = Module(new Core)
  val memBox = Module(new MemBox)
  val uart = Module(new UART)
  val clint = Module(new CLINT)
  val busArbiter = Module(
    new BusArbiter(
      2,
      3,
      Seq(Seq((0x80000000L, 0xffffffffL)), Seq((0x10000000L, 0x10000004L)), Seq((0x20000000L, 0x20000004L)))
    )
  )

  memBox.io.clock := clock
  memBox.io.reset := reset.asBool
  busArbiter.io.masters(0) <> core.io.instMemBus
  busArbiter.io.masters(1) <> core.io.dataMemBus
  busArbiter.io.slaves(0) <> memBox.io.bus
  busArbiter.io.slaves(1) <> uart.io.bus
  busArbiter.io.slaves(2) <> clint.io.bus
}
