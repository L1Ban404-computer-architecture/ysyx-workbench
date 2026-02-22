package soc

import chisel3._
import chisel3.util._
import core.Core
import core.CoreConfig
import core.pipConnect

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
  // busArbiter.io.masters(0) <> icache.io.memBus
  icache.io.memBus.ar <> busArbiter.io.masters(0).ar
  icache.io.memBus.aw <> busArbiter.io.masters(0).aw
  icache.io.memBus.w <> busArbiter.io.masters(0).w
  pipConnect(busArbiter.io.masters(0).r, icache.io.memBus.r)
  busArbiter.io.masters(0).b <> icache.io.memBus.b
  
  busArbiter.io.masters(1) <> core.io.dataMemBus
  busArbiter.io.slaves(0) <> mem.io.bus
  busArbiter.io.slaves(1) <> clint.io.bus
  busArbiter.io.slaves(2) <> uart.io.bus
}

class ysyx_25080230 extends Module {
  implicit val config: ICacheConfig = ICacheConfig()

  val io = IO(new Bundle {
    val interrupt = Input(Bool())
    val master = new AXI4BusExpand
    val slave = Flipped(new AXI4BusExpand)
  })

  val clint = Module(new CLINT)
  val core = Module(new Core()(CoreConfig(pcInit = 0x30000000L)))
  val icache = Module(new ICache)
  icache.io.cpuReq <> core.io.instMemBus

  val busArbiter = Module(
    new BusArbiter(
      masterCount = 2,
      slaveCount = 2,
      slaveArea = Seq(
        Seq((0x0f000000L, 0xffffffffL)),
        Seq((0x02000000L, 0x0200ffffL))
      )
    )
  )
  // busArbiter.io.masters(0) <> icache.io.memBus
  icache.io.memBus.ar <> busArbiter.io.masters(0).ar
  icache.io.memBus.aw <> busArbiter.io.masters(0).aw
  icache.io.memBus.w <> busArbiter.io.masters(0).w
  pipConnect(busArbiter.io.masters(0).r, icache.io.memBus.r)
  busArbiter.io.masters(0).b <> icache.io.memBus.b

  busArbiter.io.masters(1) <> core.io.dataMemBus
  AXI4BusExpandConnect(busArbiter.io.slaves(0), io.master)
  busArbiter.io.slaves(1) <> clint.io.bus

  // Set all slave outputs to 0
  io.slave.getElements.foreach { elem =>
    if (reflect.DataMirror.directionOf(elem) == ActualDirection.Output) {
      elem := 0.U
    }
  }
}

class perf extends Module {
  implicit val config: ICacheConfig = ICacheConfig()

  val io = IO(new Bundle {
    val memBus = new AXI4Bus
  })

  val core = Module(new Core()(CoreConfig(pcInit = 0x80000000L)))
  val icache = Module(new ICache)
  icache.io.cpuReq <> core.io.instMemBus

  val busArbiter = Module(
    new BusArbiter(
      masterCount = 2,
      slaveCount = 1,
      slaveArea = Seq(
        Seq((0x80000000L, 0xffffffffL))
      )
    )
  )
  // busArbiter.io.masters(0) <> icache.io.memBus
  icache.io.memBus.ar <> busArbiter.io.masters(0).ar
  icache.io.memBus.aw <> busArbiter.io.masters(0).aw
  icache.io.memBus.w <> busArbiter.io.masters(0).w
  pipConnect(busArbiter.io.masters(0).r, icache.io.memBus.r)
  busArbiter.io.masters(0).b <> icache.io.memBus.b

  busArbiter.io.masters(1) <> core.io.dataMemBus
  busArbiter.io.slaves(0) <> io.memBus
}
