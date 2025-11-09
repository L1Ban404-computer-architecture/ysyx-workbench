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
    val mcycle    = Input(UInt(32.W))
    val mcycleh   = Input(UInt(32.W))
    val mcause    = Input(UInt(32.W))
    val mtvec     = Input(UInt(32.W))
    val mepc      = Input(UInt(32.W))
    val mvendorid = Input(UInt(32.W))
    val marchid   = Input(UInt(32.W))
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

class CSRsFile extends Module {
  /* 先完成后完美，等真正需要更多CSR寄存器时再考虑如何结构化 */
  val io   = IO(
    new Bundle {
      val raddr = Input(UInt(5.W))
      val waddr = Input(UInt(5.W))
      val wdata = Input(UInt(32.W))
      val wen   = Input(Bool())
      val rdata = Output(UInt(32.W))
    }
  )
  val regs = RegInit(VecInit(Seq.fill(4096)(0.U(32.W))))

  val mcycle    = 0xb00.U
  val mcycleh   = 0xb80.U
  val mcause    = 0x342.U
  val mtvec     = 0x305.U
  val mepc      = 0x341.U
  val mvendorid = 0xf11.U
  val marchid   = 0xf12.U

  regs(mcycle)    := regs(mcycle) + 1.U
  regs(mcycleh)   := Mux(regs(mcycle) === 0xffffffff.U, regs(mcycleh) + 1.U, regs(mcycleh))
  regs(mvendorid) := 0x79737978.U // "ysyx"
  regs(marchid)   := 0x017eb1a6.U // 25080230

  when(io.wen) {
    regs(io.waddr) := io.wdata
  }

  io.rdata := regs(io.raddr)

  val cpuCsrUpdate = Module(new CsrUpdateBox)
  cpuCsrUpdate.io.mcycle    := regs(mcycle)
  cpuCsrUpdate.io.mcycleh   := regs(mcycleh)
  cpuCsrUpdate.io.mcause    := regs(mcause)
  cpuCsrUpdate.io.mtvec     := regs(mtvec)
  cpuCsrUpdate.io.mepc      := regs(mepc)
  cpuCsrUpdate.io.mvendorid := regs(mvendorid)
  cpuCsrUpdate.io.marchid   := regs(marchid)
}
