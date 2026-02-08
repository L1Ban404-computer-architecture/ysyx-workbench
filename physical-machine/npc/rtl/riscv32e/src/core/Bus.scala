package rtl.riscv32e.core

import chisel3._
import chisel3.util._
import rtl.riscv32e.core.ConSignals
/* ========== Regs Bus ========== */
class PCBus extends Bundle {
  val pc = Output(UInt(32.W))
}
class GprReadBus extends Bundle {
  val rs1 = Input(UInt(5.W))
  val rs2 = Input(UInt(5.W))
  val gpr1 = Output(UInt(32.W))
  val gpr2 = Output(UInt(32.W))
}
class GprWriteBus extends Bundle {
  val rd = Output(UInt(5.W))
  val data = Output(UInt(32.W))
}
class CsrReadBus extends Bundle {
  val addr = Input(UInt(12.W))
  val data = Output(UInt(32.W))
}
class CsrWriteBus extends Bundle {
  val conSignals = Output(new ConSignals)
  val pc = Output(UInt(32.W))
  val addr = Output(UInt(12.W))
  val data = Output(UInt(32.W))
}

/* ========== Units Bus ========== */
class IFBus extends Bundle {
  val pc = Output(UInt(32.W))
  val inst = Output(UInt(32.W))
  val resp = Output(UInt(2.W))
}
class IDBus extends Bundle {
  val conSignals = Output(new ConSignals)
  val pc = Output(UInt(32.W))
  val rd = Output(UInt(5.W))
  val csrAddr = Output(UInt(12.W))
  val imm = Output(UInt(32.W))
  val rs1data = Output(UInt(32.W))
  val rs2data = Output(UInt(32.W))
  val zimm = Output(UInt(5.W))
  val csrdata = Output(UInt(32.W))
}
class EXBus extends Bundle {
  val conSignals = Output(new ConSignals)
  val pc = Output(UInt(32.W))
  val rd = Output(UInt(5.W))
  val csrAddr = Output(UInt(12.W))
  val aluResult = Output(UInt(32.W))
  val pcOffset = Output(UInt(32.W))
  val csrWdata = Output(UInt(32.W))
  val rs2data = Output(UInt(32.W))
}
class LSBus extends Bundle {
  val conSignals = Output(new ConSignals)
  val pc = Output(UInt(32.W))
  val pcPlus4 = Output(UInt(32.W))
  val pcOffset = Output(UInt(32.W))
  val csrWdata = Output(UInt(32.W))
  val csrAddr = Output(UInt(12.W))
  val rd = Output(UInt(5.W))
  val aluResult = Output(UInt(32.W))
  val gprWdata = Output(UInt(32.W))
  val memRdata = Output(UInt(32.W))
  val memWdata = Output(UInt(32.W))
  val memWstrb = Output(UInt(4.W))
  val resp = Output(UInt(2.W))
}

/* ========== Exception Bus ========== */
class ExcpBus extends Bundle {
  val pc = Output(UInt(32.W))
  val cause = Output(UInt(32.W))
  val tval = Output(UInt(32.W))
}
