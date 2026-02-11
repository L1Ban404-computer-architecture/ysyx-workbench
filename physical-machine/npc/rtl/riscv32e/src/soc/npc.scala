package rtl.riscv32e.soc

import chisel3._
import chisel3.util._
import rtl.riscv32e.core.Core
import rtl.riscv32e.core.CoreConfig

class npc extends Module {
  implicit val config: ICacheConfig = ICacheConfig()

  val clint = Module(new CLINT)
  val uart = Module(new UART)
  val mem = Module(new SimMem)
  val core = Module(new Core()(CoreConfig(pcInit = 0x80000000L)))
  val icache = Module(new ICache)
  icache.io.cpuReq <> core.io.instMemBus

  val busArbiter = Module(
    new BusArbiter(
      masterCount = 2,
      slaveCount = 3,
      slaveArea = Seq(
        Seq((0x80000000L, 0xffffffffL)),
        Seq((0x02000000L, 0x0200ffffL)),
        Seq((0x10000000L, 0x100000ffL))
      )
    )
  )
  busArbiter.io.masters(0) <> icache.io.memBus
  busArbiter.io.masters(1) <> core.io.dataMemBus
  busArbiter.io.slaves(0) <> mem.io.bus
  busArbiter.io.slaves(1) <> clint.io.bus
  busArbiter.io.slaves(2) <> uart.io.bus
}
