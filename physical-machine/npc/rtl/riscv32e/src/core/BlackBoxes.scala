package rtl.riscv32e.core

import chisel3._
import chisel3.util._
import rtl.riscv32e.core.CSRs
/*============= Regs update =============*/
class PcUpdateBox(pcInit: Long) extends ExtModule(Map("PC_INIT" -> pcInit)) {
  val io = FlatIO(new Bundle {
    val clock = Input(Clock())
    val reset = Input(Bool())
    val pc = Input(UInt(32.W))
    val inst_end = Input(Bool())
  })
  addResource("PcUpdateBox.v")
}

class GprUpdateBox extends ExtModule {
  val io = FlatIO(new Bundle {
    val regs = Input(UInt((32 * 32).W))
  })
  addResource("GprUpdateBox.v")
}

class CsrUpdateBox extends ExtModule(Map("NUM_REGS" -> CSRs.NR_CSR.id)) {
  val io = FlatIO(new Bundle {
    val regs = Input(UInt((CSRs.NR_CSR.id * 32).W))
  })
  addResource("CsrUpdateBox.v")
}

/*============= interrupt flags =============*/
class FinishBox extends ExtModule {
  val io = FlatIO(new Bundle {
    val finish = Input(Bool())
  })
  addResource("FinishBox.v")
}

class InvalidInstBox extends ExtModule {
  val io = FlatIO(new Bundle {
    val clock = Input(Clock())
    val invFlag = Input(Bool())
    val reset = Input(Bool())
  })
  addResource("InvalidInstBox.v")
}

class ResetBox extends ExtModule {
  val io = FlatIO(new Bundle {
    val clock = Input(Clock())
    val reset = Input(Bool())
  })
  addResource("ResetBox.v")
}

class ExcpBox extends ExtModule {
  val io = FlatIO(new Bundle {
    val excpBux = Flipped(Decoupled(new ExcpBus))
  })
  addResource("ExcpBox.v")
}

/*============= Load/Store flags =============*/
class LSUpdateBox extends ExtModule {
  val io = FlatIO(new Bundle {
    val readEn = Input(Bool())
    val writeEn = Input(Bool())
    val addr = Input(UInt(32.W))
    val byteCon = Input(UInt(2.W))
    val sign = Input(Bool())
    val rdata = Input(UInt(32.W))
    val wdata = Input(UInt(32.W))
  })
  addResource("LSUpdateBox.v")
}
