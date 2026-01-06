package rtl.riscv32e.core

import chisel3._
import chisel3.util._
import rtl.riscv32e.core.{CsrUpdateBox, GprUpdateBox, PcUpdateBox}
import rtl.riscv32e.core.{CsrReadBus, CsrWriteBus, DnpcBus, GprReadBus, GprWriteBus, PCBus}

class PcFile extends Module {
  val io = IO(new Bundle {
    val dnpc = Flipped(Decoupled(new DnpcBus))
    val pc   = Decoupled(new PCBus)
  })

  io.dnpc.ready := true.B

  val pcvalid = RegInit(true.B)
  val pcReg   = RegInit("h80000000".U(32.W))
  pcvalid       := io.dnpc.valid
  pcReg         := Mux(io.dnpc.valid, io.dnpc.bits.dnpc, pcReg)
  io.pc.bits.pc := pcReg
  io.pc.valid   := pcvalid

  val pcUpdateBox = Module(new PcUpdateBox)
  pcUpdateBox.io.clock    := clock
  pcUpdateBox.io.pc       := pcReg
  pcUpdateBox.io.inst_end := io.dnpc.valid
}

class GPRsFile extends Module {
  val io = IO(
    new Bundle {
      val gprsReadBus  = new GprReadBus
      val gprsWriteBus = Flipped(Decoupled(new GprWriteBus))
    }
  )

  io.gprsWriteBus.ready := true.B

  val regs = RegInit(VecInit(Seq.fill(32)(0.U(32.W))))

  io.gprsReadBus.gpr1 := regs(io.gprsReadBus.rs1)
  io.gprsReadBus.gpr2 := regs(io.gprsReadBus.rs2)

  when(io.gprsWriteBus.valid) {
    regs(io.gprsWriteBus.bits.rd) := io.gprsWriteBus.bits.data
    regs(0)                       := 0.U
  }

  val cpuGprUpdate = Module(new GprUpdateBox)
  cpuGprUpdate.io.regs := Cat(regs.reverse)
}

object CSRs    extends Enumeration {
  val MSTATUS, MCYCLE, MCYCLEH, MCAUSE, MTVEC, MEPC, MVENDORID, MARCHID, NR_CSR = Value
}
class CSRsFile extends Module      {
  val io = IO(
    new Bundle {
      val csrsRead  = new CsrReadBus
      val csrsWrite = Flipped(Decoupled(new CsrWriteBus))
      val mtvecCSR  = Output(UInt(32.W))
      val mepcCSR   = Output(UInt(32.W))
    }
  )

  io.csrsWrite.ready := true.B

  // CSR init
  val regs = RegInit(VecInit(Seq.tabulate(CSRs.NR_CSR.id) { i =>
    if (i == CSRs.MSTATUS.id) "h00001800".U(32.W)
    else if (i == CSRs.MVENDORID.id) "h79737978".U(32.W)
    else if (i == CSRs.MARCHID.id) "h017eb1a6".U(32.W)
    else 0.U(32.W)
  }))

  // CSR update logic
  regs(CSRs.MCYCLE.id)  := regs(CSRs.MCYCLE.id) + 1.U
  regs(CSRs.MCYCLEH.id) := Mux(
    regs(CSRs.MCYCLE.id) === "hffffffff".U(32.W),
    regs(CSRs.MCYCLEH.id) + 1.U,
    regs(CSRs.MCYCLEH.id)
  )
  regs(CSRs.MCAUSE.id)  := Mux(io.csrsWrite.bits.conSignals.ecall, "h0000000b".U(32.W), regs(CSRs.MCAUSE.id))
  regs(CSRs.MEPC.id)    := Mux(io.csrsWrite.bits.conSignals.ecall, io.csrsWrite.bits.pc, regs(CSRs.MEPC.id))

  // CSR write
  val index = MuxLookup(io.csrsWrite.bits.addr, 0.U)(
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
  when(io.csrsWrite.valid) {
    regs(index) := io.csrsWrite.bits.data
  }

  // CSR read
  io.csrsRead.data := regs(index)
  io.mtvecCSR      := regs(CSRs.MTVEC.id)
  io.mepcCSR       := regs(CSRs.MEPC.id)

  // CSR update
  val cpuCsrUpdate = Module(new CsrUpdateBox)
  cpuCsrUpdate.io.regs := Cat(regs.reverse)
}
