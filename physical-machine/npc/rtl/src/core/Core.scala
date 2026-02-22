package core

import chisel3._
import chisel3.util._
import soc.AXI4Bus

class Core(
  implicit val config: CoreConfig = CoreConfig())
    extends Module {
  val io = IO(new Bundle {
    // to soc
    val instMemBus = new AXI4Bus
    val dataMemBus = new AXI4Bus
  })
  val ifu = Module(new IFU)
  val idu = Module(new IDU)
  val exu = Module(new EXU)
  val lsu = Module(new LSU)
  val wbu = Module(new WBU)
  val pcRegFile = Module(new PcFile)
  val gprRegFile = Module(new GPRsFile)
  val csrRegFile = Module(new CSRsFile)

  io.instMemBus <> ifu.io.instMemBus
  io.dataMemBus <> lsu.io.dataMemBus

  pipConnect(pcRegFile.io.pcRBus, ifu.io.pcRBus)
  pipConnect(ifu.io.ifBus, idu.io.ifBus)
  pipConnect(idu.io.idBus, exu.io.idBus)
  idu.io.gprRead <> gprRegFile.io.gprsReadBus
  idu.io.csrRead <> csrRegFile.io.csrsRead
  // StageConnect(exu.io.exBus, lsu.io.exBus)
  pipConnect(exu.io.exBus, lsu.io.exBus)
  pipConnect(lsu.io.lsBus, wbu.io.lsBus)
  wbu.io.mtvecCSR := csrRegFile.io.mtvecCSR
  wbu.io.mepcCSR := csrRegFile.io.mepcCSR
  wbu.io.pcWBus <> pcRegFile.io.pcWBus
  wbu.io.gprWbus <> gprRegFile.io.gprsWriteBus
  wbu.io.csrWbus <> csrRegFile.io.csrsWrite

  val enableDebugger = scala.sys.env.getOrElse("CONFIG_PERF", "0") == "0"
  if (enableDebugger) {
    val debugger = Module(new Debugger)
    debugger.io.pcVaild := pcRegFile.io.pcRBus.valid
    debugger.io.pcReady := pcRegFile.io.pcRBus.ready
    debugger.io.pcBits := pcRegFile.io.pcRBus.bits
    debugger.io.ifVaild := ifu.io.ifBus.valid
    debugger.io.ifReady := ifu.io.ifBus.ready
    debugger.io.ifBits := ifu.io.ifBus.bits
    debugger.io.idVaild := idu.io.idBus.valid
    debugger.io.idReady := idu.io.idBus.ready
    debugger.io.idBits := idu.io.idBus.bits
    debugger.io.exVaild := exu.io.exBus.valid
    debugger.io.exReady := exu.io.exBus.ready
    debugger.io.exBits := exu.io.exBus.bits
    debugger.io.lsVaild := lsu.io.lsBus.valid
    debugger.io.lsReady := lsu.io.lsBus.ready
    debugger.io.lsBits := lsu.io.lsBus.bits
    debugger.io.pcWVaild := wbu.io.pcWBus.valid
    debugger.io.pcWReady := wbu.io.pcWBus.ready
    debugger.io.pcWBits := wbu.io.pcWBus.bits
    debugger.io.gprWVaild := wbu.io.gprWbus.valid
    debugger.io.gprWReady := wbu.io.gprWbus.ready
    debugger.io.gprWBits := wbu.io.gprWbus.bits
  }
}

object StageConnect {
  def apply[T <: Data](left: DecoupledIO[T], right: DecoupledIO[T]) = {
    val arch = "multi"
    if (arch == "single") {
      right.bits := left.bits
      right.valid := true.B
      left.ready := true.B
    } else if (arch == "multi") { right <> left }
    else if (arch == "pipeline") { right <> RegEnable(left, left.fire) }
    else if (arch == "ooo") { right <> Queue(left, 16) }
  }
}

object pipConnect {
  def apply[T <: Data](left: DecoupledIO[T], right: DecoupledIO[T]) = {
    val idle :: waitReady :: Nil = Enum(2)
    val state = RegInit(idle)
    when(left.fire) {
      state := waitReady
    }.elsewhen(right.fire) {
      state := idle
    }
    left.ready := (state === idle) || right.fire
    right.valid := (state === waitReady)
    right.bits <> RegEnable(left.bits, left.fire)
  }
}
