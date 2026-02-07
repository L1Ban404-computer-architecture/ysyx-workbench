package rtl.riscv32e.core

import chisel3._
import chisel3.util._
import rtl.riscv32e.soc.AXI4Bus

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
  val excpU = Module(new ExcpU)
  val pcRegFile = Module(new PcFile)
  val gprRegFile = Module(new GPRsFile)
  val csrRegFile = Module(new CSRsFile)

  io.instMemBus <> ifu.io.instMemBus
  io.dataMemBus <> lsu.io.dataMemBus

  StageConnect(pcRegFile.io.pcRBus, ifu.io.pcRBus)
  StageConnect(ifu.io.ifBus, idu.io.ifBus)
  StageConnect(idu.io.idBus, exu.io.idBus)
  idu.io.gprRead <> gprRegFile.io.gprsReadBus
  idu.io.csrRead <> csrRegFile.io.csrsRead
  // StageConnect(exu.io.exBus, lsu.io.exBus)
  pipConnect(exu.io.exBus, lsu.io.exBus)
  StageConnect(lsu.io.lsBus, wbu.io.lsBus)
  excpU.io.ifExcpBus <> ifu.io.excpBus
  excpU.io.lsuExcpBus <> lsu.io.excpBus
  wbu.io.mtvecCSR := csrRegFile.io.mtvecCSR
  wbu.io.mepcCSR := csrRegFile.io.mepcCSR
  wbu.io.pcWBus <> pcRegFile.io.pcWBus
  wbu.io.gprWbus <> gprRegFile.io.gprsWriteBus
  wbu.io.csrWbus <> csrRegFile.io.csrsWrite

  val resetBox = Module(new ResetBox)
  resetBox.io.clock := clock
  resetBox.io.reset := reset.asBool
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
