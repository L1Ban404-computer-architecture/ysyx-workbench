package rtl.riscv32e

import chisel3._
import chisel3.util._

class GprUpdateBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val regs = Input(Vec(32, UInt(32.W)))
  })
  addResource("GprUpdateBox.v")
}

class CsrUpdateBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val regs = Input(Vec(7, UInt(32.W)))
  })
  addResource("CsrUpdateBox.v")
}

class GPRsFile extends Module {
  val io   = IO(
    new Bundle {
      val rs1     = Input(UInt(5.W))   // source register 1 address
      val rs2     = Input(UInt(5.W))   // source register 2 address
      val waddr   = Input(UInt(5.W))   // destination register address
      val wdata   = Input(UInt(32.W))  // data to write back to register file
      val wen     = Input(Bool())      // write enable
      val rs1data = Output(UInt(32.W)) // value of source register 1
      val rs2data = Output(UInt(32.W)) // value of source register 2
      val a0      = Output(UInt(32.W)) // register x10 (a0)
    }
  )
  val regs = RegInit(VecInit(Seq.fill(32)(0.U(32.W))))

  io.rs1data := Mux(io.rs1 === 0.U, 0.U, regs(io.rs1))
  io.rs2data := Mux(io.rs2 === 0.U, 0.U, regs(io.rs2))

  when(io.wen) {
    regs(io.waddr) := io.wdata
  }
  io.a0 := regs(10) // a0 is x10

  val cpuGprUpdate = Module(new GprUpdateBox)
  cpuGprUpdate.io.regs := regs
}

class CSRIndex extends Module {
  val io        = IO(
    new Bundle {
      val addr  = Input(UInt(12.W))
      val index = Output(UInt(3.W))
    }
  )
  val mcycle    = 0xb00.U(12.W)
  val mcycleh   = 0xb80.U(12.W)
  val mcause    = 0x342.U(12.W)
  val mtvec     = 0x305.U(12.W)
  val mepc      = 0x341.U(12.W)
  val mvendorid = 0xf11.U(12.W)
  val marchid   = 0xf12.U(12.W)
  io.index := MuxLookup(io.addr, 0.U)(
    Seq(
      mcycle    -> 0.U(3.W),
      mcycleh   -> 1.U(3.W),
      mcause    -> 2.U(3.W),
      mtvec     -> 3.U(3.W),
      mepc      -> 4.U(3.W),
      mvendorid -> 5.U(3.W),
      marchid   -> 6.U(3.W)
    )
  )
}

class CSRsFile extends Module {
  /* 先完成后完美，等真正需要更多CSR寄存器时再考虑如何结构化 */
  val io   = IO(
    new Bundle {
      val addr  = Input(UInt(12.W))
      val wdata = Input(UInt(32.W))
      val wen   = Input(Bool())
      val rdata = Output(UInt(32.W))
    }
  )
  val regs = RegInit(VecInit(Seq.fill(7)(0.U(32.W))))

  regs(0) := regs(0) + 1.U
  regs(1) := Mux(regs(0) === "hffffffff".U(32.W), regs(1) + 1.U, regs(1))
  regs(5) := "h79737978".U(32.W) // "ysyx"
  regs(6) := "h017eb1a6".U(32.W) // 25080230

  val csrIndex = Module(new CSRIndex)
  csrIndex.io.addr := io.addr
  val index = csrIndex.io.index

  when(io.wen) {
    regs(index) := io.wdata
  }

  io.rdata := regs(index)

  val cpuCsrUpdate = Module(new CsrUpdateBox)
  cpuCsrUpdate.io.regs := regs

}
