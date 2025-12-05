package rtl.riscv32e.RegsFile

import chisel3._
import chisel3.util._
import rtl.riscv32e.Unit.ConSignals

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
  regs(0) := 0.U      // x0 is always 0
  io.a0   := regs(10) // a0 is x10

  val cpuGprUpdate = Module(new GprUpdateBox)
  cpuGprUpdate.io.regs := Cat(regs.reverse)
}

object CSRs extends Enumeration {
  val MSTATUS, MCYCLE, MCYCLEH, MCAUSE, MTVEC, MEPC, MVENDORID, MARCHID, NR_CSR = Value
}

class CSRsFile extends Module {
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
  val regs = RegInit(VecInit(Seq.tabulate(CSRs.NR_CSR.id) { i =>
    if (i == CSRs.MSTATUS.id) "h00001800".U(32.W)
    else if (i == CSRs.MVENDORID.id) "h79737978".U(32.W)
    else if (i == CSRs.MARCHID.id) "h017eb1a6".U(32.W)
    else 0.U(32.W)
  }))

  val index = MuxLookup(io.addr, 0.U)(
    Seq(
      0x300.U -> CSRs.MSTATUS.id.U,
      0xb00.U -> CSRs.MCYCLE.id.U,
      0xb80.U -> CSRs.MCYCLEH.id.U,
      0x342.U -> CSRs.MCAUSE.id.U,
      0x305.U -> CSRs.MTVEC.id.U,
      0x341.U -> CSRs.MEPC.id.U,
      0xf11.U -> CSRs.MVENDORID.id.U,
      0xf12.U -> CSRs.MARCHID.id.U
    )
  )
// CSR update logic
  regs(CSRs.MCYCLE.id) := regs(CSRs.MCYCLE.id) + 1.U
  regs(CSRs.MCYCLEH.id) := Mux(
    regs(CSRs.MCYCLE.id) === "hffffffff".U(32.W),
    regs(CSRs.MCYCLEH.id) + 1.U,
    regs(CSRs.MCYCLEH.id)
  )
  regs(CSRs.MCAUSE.id)  := Mux(io.conSignals.ecall, "h0000000b".U(32.W), regs(CSRs.MCAUSE.id))
  regs(CSRs.MEPC.id)    := Mux(io.conSignals.ecall, io.pc, regs(CSRs.MEPC.id))

// CSR write and read
  when(io.conSignals.csrWen) {
    regs(index) := io.wdata
  }
  io.rdata := regs(index)

  val cpuCsrUpdate = Module(new CsrUpdateBox)
  cpuCsrUpdate.io.regs := Cat(regs.reverse)

  io.mtvecCSR := regs(CSRs.MTVEC.id)
  io.mepcCSR  := regs(CSRs.MEPC.id)
}
