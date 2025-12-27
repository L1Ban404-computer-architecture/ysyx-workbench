package rtl.riscv32e

import chisel3._
import chisel3.util._

class Core extends Module {
  val fetch      = Module(new IFU)
  val decode     = Module(new IDU)
  val execute    = Module(new EXU)
  val memory     = Module(new LSU)
  val writeback  = Module(new WBU)
  val pcRegFile  = Module(new PcFile)
  val gprRegFile = Module(new GPRsFile)
  val csrRegFile = Module(new CSRsFile)

  StageConnect(pcRegFile.io.pc, fetch.io.pc)
  StageConnect(fetch.io.ifBus, decode.io.ifBus)
  StageConnect(decode.io.idBus, execute.io.idBus)
  decode.io.gprRead <> gprRegFile.io.gprsReadBus
  decode.io.csrRead <> csrRegFile.io.csrsRead
  StageConnect(execute.io.exBus, memory.io.exBus)
  StageConnect(memory.io.lsBus, writeback.io.lsBus)
  writeback.io.mtvecCSR := csrRegFile.io.mtvecCSR
  writeback.io.mepcCSR  := csrRegFile.io.mepcCSR
  writeback.io.dnpcBus <> pcRegFile.io.dnpc
  writeback.io.gprWbus <> gprRegFile.io.gprsWriteBus
  writeback.io.csrWbus <> csrRegFile.io.csrsWrite
}

object StageConnect {
  def apply[T <: Data](left: DecoupledIO[T], right: DecoupledIO[T]) = {
    val arch = "multi"
    if (arch == "single") {
      right.bits  := left.bits
      right.valid := true.B
      left.ready  := true.B
    } else if (arch == "multi") { right <> left }
    else if (arch == "pipeline") { right <> RegEnable(left, left.fire) }
    else if (arch == "ooo") { right <> Queue(left, 16) }
  }
}
