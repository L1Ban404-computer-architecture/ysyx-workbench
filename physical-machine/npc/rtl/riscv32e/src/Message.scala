package rtl.riscv32e

import chisel3._
import chisel3.util._
/* ========== Regs Bus ========== */
class DnpcBus extends Bundle {
  val dnpc = Output(UInt(32.W))
}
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
  val pcOffset = Output(UInt(32.W))
  val csrWdata = Output(UInt(32.W))
  val csrAddr = Output(UInt(12.W))
  val rd = Output(UInt(5.W))
  val aluResult = Output(UInt(32.W))
  val memRdata = Output(UInt(32.W))
}

class AXI4LiteBus extends Bundle {
  // AXI4-Lite Master Read Address Channel
  val ar = new Bundle {
    val addr = Output(UInt(32.W))
    val valid = Output(Bool())
    val ready = Input(Bool())
  }
  // AXI4-Lite Master Read Data Channel
  val r = new Bundle {
    val data = Input(UInt(32.W))
    val valid = Input(Bool())
    val ready = Output(Bool())
  }
  // AXI4-Lite Master Write Address Channel
  val aw = new Bundle {
    val addr = Output(UInt(32.W))
    val valid = Output(Bool())
    val ready = Input(Bool())
  }
  // AXI4-Lite Master Write Data Channel
  val w = new Bundle {
    val data = Output(UInt(32.W))
    val strb = Output(UInt(4.W))
    val valid = Output(Bool())
    val ready = Input(Bool())
  }
  // AXI4-Lite Master Write Response Channel
  val b = new Bundle {
    val valid = Input(Bool())
    val ready = Output(Bool())
  }
}
