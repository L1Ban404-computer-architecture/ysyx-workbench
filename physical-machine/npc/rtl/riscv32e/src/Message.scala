package rtl.riscv32e

import chisel3._
import chisel3.util._
/* ========== Regs Bus ========== */
class DnpcBus     extends Bundle {
  val dnpc = Output(UInt(32.W))
}
class GprReadBus  extends Bundle {
  val rs1  = Output(UInt(5.W))
  val rs2  = Output(UInt(5.W))
  val gpr1 = Input(UInt(32.W))
  val gpr2 = Input(UInt(32.W))
}
class GprWriteBus extends Bundle {
  val rd   = Output(UInt(5.W))
  val data = Output(UInt(32.W))
}
class CsrReadBus  extends Bundle {
  val addr = Output(UInt(12.W))
  val data = Input(UInt(32.W))
}
class CsrWriteBus extends Bundle {
  val conSignals = Output(new ConSignals)
  val pc         = Output(UInt(32.W))
  val addr       = Output(UInt(12.W))
  val data       = Output(UInt(32.W))
}

/* ========== Units Bus ========== */
class InstFetchBus extends Bundle {
  val pc   = Output(UInt(32.W))
  val inst = Output(UInt(32.W))
}
class DecodeBus    extends Bundle {
  val conSignals = Output(new ConSignals)
  val imm        = Output(UInt(32.W))
  val rs1data    = Output(UInt(32.W))
  val rs2data    = Output(UInt(32.W))
  val zimm       = Output(UInt(5.W))
  val csrdata    = Output(UInt(32.W))
}
