package rtl.riscv32e

import chisel3._
import chisel3.util._

class Core extends Module {
  val io = IO(new Bundle {
    val pcout  = Output(UInt(32.W))
    val instin = Input(UInt(32.W))
  })

  val fetch      = Module(new Fetch)
  val decode     = Module(new Decoder)
  val execute    = Module(new Execute)
  val memory     = Module(new Memory)
  val writeback  = Module(new WriteBack)
  val pcRegFile  = Module(new PcFile)
  val gprRegFile = Module(new GPRsFile)
  val csrRegFile = Module(new CSRsFile)

  StageConnect(pcRegFile.io.pc, fetch.io.pc)
  StageConnect(fetch.io.instFetch, decode.io.instFetch)
  StageConnect(decode.io.decode, execute.io.decode)
  decode.io.gprRead <> gprRegFile.io.gprsReadBus
  decode.io.csrRead <> csrRegFile.io.csrsRead
  StageConnect(execute.io.execute, memory.io.execute)
  StageConnect(memory.io.memoryBus, writeback.io.memory)
  writeback.io.mtvecCSR := csrRegFile.io.mtvecCSR
  writeback.io.mepcCSR  := csrRegFile.io.mepcCSR
  StageConnect(writeback.io.dnpcBus, pcRegFile.io.dnpc)
  StageConnect(writeback.io.gprWbus, gprRegFile.io.gprsWriteBus)
  StageConnect(writeback.io.csrWbus, csrRegFile.io.csrsWrite)

  io.pcout  := fetch.io.pcout
  io.instin := fetch.io.instFetch.bits.inst
}

object StageConnect {
  def apply[T <: Data](left: DecoupledIO[T], right: DecoupledIO[T]) = {
    val arch = "single"
    if (arch == "single" || arch == "multi") { right <> left }
    else if (arch == "pipeline") { right <> RegEnable(left, left.fire) }
    else if (arch == "ooo") { right <> Queue(left, 16) }
  }
}
