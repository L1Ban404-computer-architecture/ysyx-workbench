package riscv

import chisel3._
import chisel3.util._

class CoreRequest extends Bundle {
  val addr = UInt(32.W)
  val write = Bool()
  val size = UInt(2.W)
  val wdata = UInt(32.W)
}
class CoreResponse extends Bundle {
  val rdata = UInt(32.W)
  val error = Bool()
}
class CoreBusPort extends Bundle {
  val req = Decoupled(new CoreRequest)
  val rsp = Flipped(Decoupled(new CoreResponse))
}
class ExceptionInfo extends Bundle {
  val valid = Bool()
  val cause = UInt(4.W)
  val tval = UInt(32.W)
}
class Trace extends Bundle {
  val pc = UInt(32.W)
  val instr = UInt(32.W)
  val instid = UInt(64.W)
  val category = UInt(3.W)
  val redirect = Bool()
  val target = UInt(32.W)
  val memOp = UInt(2.W)
  val memSize = UInt(2.W)
  val memAddr = UInt(32.W)
  val memData = UInt(32.W)
}
class FetchPacket extends Bundle {
  val trace = new Trace
  val predicted = Bool()
  val exception = new ExceptionInfo
}
class DecodePacket extends Bundle {
  val fetch = new FetchPacket
  val decoded = new Decoded
  val a = UInt(32.W)
  val b = UInt(32.W)
}
class CommitPacket extends Bundle {
  val trace = new Trace
  val exception = new ExceptionInfo
  val rd = UInt(5.W)
  val write = Bool()
  val ready = Bool()
  val value = UInt(32.W)
  val isMret = Bool()
  val csrCmd = CsrCmd()
  val csrIndex = CsrIndex()
  val csrWrite = Bool()
}
class MemoryPacket extends Bundle {
  val commit = new CommitPacket
  val memory = Bool()
  val write = Bool()
  val size = UInt(2.W)
  val signExt = Bool()
  val wdata = UInt(32.W)
}
class Retire extends Bundle {
  val valid = Bool()
  val pc = UInt(32.W)
  val instr = UInt(32.W)
  val instid = UInt(64.W)
  val redirect_valid = Bool()
  val redirect_target = UInt(32.W)
  val mem_op = UInt(2.W)
  val mem_size = UInt(2.W)
  val mem_addr = UInt(32.W)
  val mem_data = UInt(32.W)
  val gpr_we = Bool()
  val gpr_waddr = UInt(5.W)
  val gpr_wdata = UInt(32.W)
  val mstatus = UInt(32.W)
  val mtvec = UInt(32.W)
  val mepc = UInt(32.W)
  val mcause = UInt(32.W)
  val mtval = UInt(32.W)
}
class BusStats extends Bundle {
  val response_count = UInt(64.W)
  val latency_cycle_sum = UInt(64.W)
  val request_stall_cycle_count = UInt(64.W)
  val response_stall_cycle_count = UInt(64.W)
}
class Performance extends Bundle {
  val cycle_count = UInt(64.W)
  val instret_count = UInt(64.W)
  val redirect_count = UInt(64.W)
  val if_local_stall_cycle_count = UInt(64.W)
  val class_instret_count = Vec(7, UInt(64.W))
  val class_id_local_stall_cycle_count = Vec(7, UInt(64.W))
  val class_ex_local_stall_cycle_count = Vec(7, UInt(64.W))
  val class_mem_local_stall_cycle_count = Vec(7, UInt(64.W))
  val class_wb_local_stall_cycle_count = Vec(7, UInt(64.W))
  val imem = new BusStats
  val dmem = new BusStats
}

/** A one-entry elastic register, using the library Queue for storage/handshake. */
object Pipeline {
  def apply[T <: Data](gen: T, flush: Bool): Queue[T] = {
    val q = Module(new Queue(gen, 1, pipe = true, flow = false, hasFlush = true))
    q.io.flush.get := flush
    q
  }
}
