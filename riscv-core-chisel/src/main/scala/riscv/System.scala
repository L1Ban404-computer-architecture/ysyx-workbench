package riscv

import chisel3._

/** SoC integration follows the existing CoreBus/CLINT/cache/AXI boundaries. */
class RiscvSystem(rve: Boolean = true) extends Module {
  val io = IO(new Bundle {
    val axi = new Axi4Port
    val retire = Output(new Retire)
    val performance = Output(new Performance)
    val icache = Output(new ICacheStats)
  })
  val core = Module(new RiscvCore(rve))
  val router = Module(new CoreBusRouter)
  val clint = Module(new Clint)
  val memory = Module(new MemAxi)
  val cache = Module(new ICache)
  val arbiter = Module(new AxiArbiter)
  core.io.bootPc := "h30000000".U
  core.io.imem <> cache.io.bus
  core.io.dmem <> router.io.up
  router.io.device <> clint.io.bus
  router.io.fallback <> memory.io.bus
  cache.io.flush := core.io.flush
  cache.io.invalidate := core.io.invalidate
  arbiter.io.instruction <> cache.io.axi
  arbiter.io.data <> memory.io.axi
  io.axi <> arbiter.io.out
  io.retire := core.io.retire
  io.performance := core.io.performance
  io.icache := cache.io.stats
}
