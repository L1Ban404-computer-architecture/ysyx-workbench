package rtl.riscv32e

import chisel3._
import chisel3.util._

class Core extends Module {
  val ifu = Module(new IFU)
  val idu = Module(new IDU)
  val exu = Module(new EXU)
  val lsu = Module(new LSU)
  val wbu = Module(new WBU)
  val pcRegFile = Module(new PcFile)
  val gprRegFile = Module(new GPRsFile)
  val csrRegFile = Module(new CSRsFile)

  StageConnect(pcRegFile.io.pc, ifu.io.regPcBus)
  StageConnect(ifu.io.ifBus, idu.io.ifBus)
  StageConnect(idu.io.idBus, exu.io.idBus)
  idu.io.gprRead <> gprRegFile.io.gprsReadBus
  idu.io.csrRead <> csrRegFile.io.csrsRead
  StageConnect(exu.io.exBus, lsu.io.exBus)
  StageConnect(lsu.io.lsBus, wbu.io.lsBus)
  wbu.io.mtvecCSR := csrRegFile.io.mtvecCSR
  wbu.io.mepcCSR := csrRegFile.io.mepcCSR
  wbu.io.dnpcBus <> pcRegFile.io.dnpc
  wbu.io.gprWbus <> gprRegFile.io.gprsWriteBus
  wbu.io.csrWbus <> csrRegFile.io.csrsWrite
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
