package rtl.riscv32e.core

import chisel3._
import chisel3.util._
import rtl.riscv32e.core.CSRs
/*============= Regs update =============*/
class PcUpdateBox(pcInit: Long) extends BlackBox(Map("PC_INIT" -> pcInit)) with HasBlackBoxResource {
  val io = IO(new Bundle {
    val clock = Input(Clock())
    val reset = Input(Bool())
    val pc = Input(UInt(32.W))
    val inst_end = Input(Bool())
  })
  addResource("PcUpdateBox.v")
}

class GprUpdateBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val regs = Input(UInt((32 * 32).W))
  })
  addResource("GprUpdateBox.v")
}

class CsrUpdateBox extends BlackBox(Map("NUM_REGS" -> CSRs.NR_CSR.id)) with HasBlackBoxResource {
  val io = IO(new Bundle {
    val regs = Input(UInt((CSRs.NR_CSR.id * 32).W))
  })
  addResource("CsrUpdateBox.v")
}

/*============= interrupt flags =============*/
class FinishBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val finish = Input(Bool())
  })
  addResource("FinishBox.v")
}

class InvalidInstBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val clock = Input(Clock())
    val invFlag = Input(Bool())
    val reset = Input(Bool())
  })
  addResource("InvalidInstBox.v")
}

class ResetBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val clock = Input(Clock())
    val reset = Input(Bool())
  })
  addResource("ResetBox.v")
}

class ExcpBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val excpBux = Flipped(Decoupled(new ExcpBus))
  })
  addResource("ExcpBox.v")
}

/*============= Load/Store flags =============*/
class LSUpdateBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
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
