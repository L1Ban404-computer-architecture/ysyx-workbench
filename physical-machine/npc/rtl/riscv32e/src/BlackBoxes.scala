package rtl.riscv32e

import chisel3._
import chisel3.util._
/*============= Regs update =============*/
class PcUpdateBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val clock = Input(Clock())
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

/*============= memory access =============*/
class MemBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val clock = Input(Clock())
    val reset = Input(Bool())
    // AR channel (Read Address)
    val araddr = Input(UInt(32.W))
    val arvalid = Input(Bool())
    val arready = Output(Bool())
    // R channel (Read Data)
    val rdata = Output(UInt(32.W))
    val rresp = Output(UInt(2.W))
    val rvalid = Output(Bool())
    val rready = Input(Bool())
    // AW channel (Write Address)
    val awaddr = Input(UInt(32.W))
    val awvalid = Input(Bool())
    val awready = Output(Bool())
    // W channel (Write Data)
    val wdata = Input(UInt(32.W))
    val wstrb = Input(UInt(4.W))
    val wvalid = Input(Bool())
    val wready = Output(Bool())
    // B channel (Write Response)
    // val bresp = Output(UInt(2.W))
    val bvalid = Output(Bool())
    val bready = Input(Bool())
  })
  addResource("MemBox.v")
}

class InstMemBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val clock = Input(Clock())
    val reset = Input(Bool())

    // AR channel (Read Address)
    val araddr = Input(UInt(32.W))
    val arvalid = Input(Bool())
    val arready = Output(Bool())

    // R channel (Read Data)
    val rdata = Output(UInt(32.W))
    // val rresp = Output(UInt(2.W))
    val rvalid = Output(Bool())
    val rready = Input(Bool())
  })
  addResource("InstMemBox.v")
}
