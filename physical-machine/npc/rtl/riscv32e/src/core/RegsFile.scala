package rtl.riscv32e.core

import chisel3._
import chisel3.util._

class PcFile(
  implicit val config: CoreConfig)
    extends Module {
  val io = IO(new Bundle {
    val pcWBus = Flipped(Decoupled(new PCBus))
    val pcRBus = Decoupled(new PCBus)
  })

  val pcReg = RegInit(config.pcInit.U(32.W))
  pcReg := Mux(io.pcWBus.fire, io.pcWBus.bits.pc, pcReg)
  io.pcRBus.bits.pc := pcReg

  val pcBusIdle :: pcBusWaitReady :: Nil = Enum(2)
  val pcState = RegInit(pcBusWaitReady)
  when(io.pcWBus.fire) {
    pcState := pcBusWaitReady
  }.elsewhen(io.pcRBus.fire) {
    pcState := pcBusIdle
  }
  io.pcWBus.ready := (pcState === pcBusIdle) || io.pcRBus.fire
  io.pcRBus.valid := (pcState === pcBusWaitReady) && !reset.asBool

  val pcUpdateBox = Module(new PcUpdateBox(config.pcInit))
  pcUpdateBox.io.clock := clock
  pcUpdateBox.io.reset := reset.asBool
  pcUpdateBox.io.pc := io.pcWBus.bits.pc
  pcUpdateBox.io.inst_end := io.pcWBus.fire
}

class GPRsFile extends Module {
  val io = IO(
    new Bundle {
      val gprsReadBus = new GprReadBus
      val gprsWriteBus = Flipped(Decoupled(new GprWriteBus))
    }
  )

  io.gprsWriteBus.ready := true.B

  val regs = RegInit(VecInit(Seq.fill(32)(0.U(32.W))))

  io.gprsReadBus.gpr1 := regs(io.gprsReadBus.rs1)
  io.gprsReadBus.gpr2 := regs(io.gprsReadBus.rs2)

  when(io.gprsWriteBus.valid) {
    regs(io.gprsWriteBus.bits.rd) := io.gprsWriteBus.bits.data
    regs(0) := 0.U
  }

  val cpuGprUpdate = Module(new GprUpdateBox)
  cpuGprUpdate.io.regs := Cat(regs.reverse)
}

object CSRs extends Enumeration {
  val MSTATUS, MCYCLE, MCYCLEH, MCAUSE, MTVEC, MEPC, MVENDORID, MARCHID, NR_CSR = Value
}
class CSRsFile extends Module {
  val io = IO(
    new Bundle {
      val csrsRead = new CsrReadBus
      val csrsWrite = Flipped(Decoupled(new CsrWriteBus))
      val mtvecCSR = Output(UInt(32.W))
      val mepcCSR = Output(UInt(32.W))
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
  regs(CSRs.MCYCLE.id) := regs(CSRs.MCYCLE.id) + 1.U
  regs(CSRs.MCYCLEH.id) := Mux(
    regs(CSRs.MCYCLE.id) === "hffffffff".U(32.W),
    regs(CSRs.MCYCLEH.id) + 1.U,
    regs(CSRs.MCYCLEH.id)
  )
  regs(CSRs.MCAUSE.id) := Mux(io.csrsWrite.bits.conSignals.ecall, "h0000000b".U(32.W), regs(CSRs.MCAUSE.id))
  regs(CSRs.MEPC.id) := Mux(io.csrsWrite.bits.conSignals.ecall, io.csrsWrite.bits.pc, regs(CSRs.MEPC.id))

  // CSR write
  val writeIndex = MuxLookup(io.csrsWrite.bits.addr, 0.U)(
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
    regs(writeIndex) := io.csrsWrite.bits.data
  }

  // CSR read
  val readIndex = MuxLookup(io.csrsRead.addr, 0.U)(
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
  io.csrsRead.data := regs(readIndex)
  io.mtvecCSR := regs(CSRs.MTVEC.id)
  io.mepcCSR := regs(CSRs.MEPC.id)

  // CSR update
  val cpuCsrUpdate = Module(new CsrUpdateBox)
  cpuCsrUpdate.io.regs := Cat(regs.reverse)
}
