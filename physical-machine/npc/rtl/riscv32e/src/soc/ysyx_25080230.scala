package rtl.riscv32e.soc

import chisel3._
import chisel3.util._
import rtl.riscv32e.core.Core
import rtl.riscv32e.core.CoreConfig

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
  busArbiter.io.masters(0) <> icache.io.memBus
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
