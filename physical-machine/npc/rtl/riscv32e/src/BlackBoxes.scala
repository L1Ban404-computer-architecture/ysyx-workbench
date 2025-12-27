package rtl.riscv32e

import chisel3._
import chisel3.util._
/*============= Regs update =============*/
class PcUpdateBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val clock    = Input(Clock())
    val pc       = Input(UInt(32.W))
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
    val clock   = Input(Clock())
    val invFlag = Input(Bool())
    val reset   = Input(Bool())
  })
  addResource("InvalidInstBox.v")
}

/*============= memory access =============*/
class InstReadBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val clock     = Input(Clock())
    val reset     = Input(Bool())
    val pcValid   = Input(Bool())
    val pc        = Input(UInt(32.W))
    val instValid = Output(Bool())
    val inst      = Output(UInt(32.W))
  })
  addResource("InstReadBox.v")
}

// class MemReadBox extends BlackBox with HasBlackBoxResource {
//   val io = IO(new Bundle {
//     val byteCon  = Input(UInt(2.W))
//     val ren      = Input(Bool())
//     val sign_sel = Input(Bool())
//     val addr     = Input(UInt(32.W))
//     val rdata    = Output(UInt(32.W))
//   })
//   addResource("MemReadBox.v")
// }

// class MemWriteBox extends BlackBox with HasBlackBoxResource {
//   val io = IO(new Bundle {
//     val clk     = Input(Clock())
//     val wen     = Input(Bool())
//     val byteCon = Input(UInt(2.W))
//     val addr    = Input(UInt(32.W))
//     val wdata   = Input(UInt(32.W))
//   })
//   addResource("MemWriteBox.v")
// }

class MemBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val clock = Input(Clock())
    val reset = Input(Bool())

    val reqValid   = Input(Bool())
    val reqReady   = Output(Bool())
    val reqAddr    = Input(UInt(32.W))
    val reqWen     = Input(Bool())
    val reqRen     = Input(Bool())
    val reqBytenum = Input(UInt(8.W)) // 1, 2, or 4 bytes
    val reqWdata   = Input(UInt(32.W))

    val respValid = Output(Bool())
    val respReady = Input(Bool())
    val respRdata = Output(UInt(32.W))
  })
  addResource("MemBox.v")
}
