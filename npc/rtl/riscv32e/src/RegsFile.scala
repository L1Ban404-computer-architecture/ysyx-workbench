package rtl.riscv32e

import chisel3._
import chisel3.util._

class GprUpdateBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val regs = Input(UInt((32 * 32).W))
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
  cpuGprUpdate.io.regs := Cat(regs.reverse)
}

class CSRsFile extends Module {
  /* 先完成后完美，等真正需要更多CSR寄存器时再考虑如何结构化 */
  val io   = IO(
    new Bundle {
      val addr       = Input(UInt(12.W))
      val wdata      = Input(UInt(32.W))
      val pc         = Input(UInt(32.W))
      val conSignals = Input(new ConSignals())
      val rdata      = Output(UInt(32.W))
      val mtvecCSR   = Output(UInt(32.W))
      val mepcCSR    = Output(UInt(32.W))
    }
  )
  val regs = RegInit(VecInit(Seq.fill(7)(0.U(32.W))))

  val mcycle    = 0.U(3.W)
  val mcycleh   = 1.U(3.W)
  val mcause    = 2.U(3.W)
  val mtvec     = 3.U(3.W)
  val mepc      = 4.U(3.W)
  val mvendorid = 5.U(3.W)
  val marchid   = 6.U(3.W)
  val index     = MuxLookup(io.addr, 0.U)(
    Seq(
      0xb00.U -> mcycle,
      0xb80.U -> mcycleh,
      0x342.U -> mcause,
      0x305.U -> mtvec,
      0x341.U -> mepc,
      0xf11.U -> mvendorid,
      0xf12.U -> marchid
    )
  )

  regs(mcycle)    := regs(mcycle) + 1.U
  regs(mcycleh)   := Mux(regs(mcycle) === "hffffffff".U(32.W), regs(mcycleh) + 1.U, regs(mcycleh))
  regs(mcause)    := Mux(io.conSignals.ecall, "h0000000b".U(32.W), regs(mcause))
  regs(mepc)      := Mux(io.conSignals.ecall, io.pc, regs(mepc))
  regs(mvendorid) := "h79737978".U(32.W) // "ysyx"
  regs(marchid)   := "h017eb1a6".U(32.W) // 25080230

  when(io.conSignals.csrWen) {
    regs(index) := io.wdata
  }

  io.rdata := regs(index)

  val cpuCsrUpdate = Module(new CsrUpdateBox)
  cpuCsrUpdate.io.regs := regs

  io.mtvecCSR := regs(mtvec)
  io.mepcCSR  := regs(mepc)
}
