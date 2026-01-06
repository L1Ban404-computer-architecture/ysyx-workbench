package rtl.riscv32e.core

import chisel3._
import chisel3.util._
import rtl.riscv32e.core.ConFlags
import rtl.riscv32e.core.{CsrWriteBus, DnpcBus, GprWriteBus, LSBus}

class WBU extends Module {
  val io = IO(
    new Bundle {
      val lsBus    = Flipped(Decoupled(new LSBus))
      val dnpcBus  = Decoupled(new DnpcBus)
      val gprWbus  = Decoupled(new GprWriteBus)
      val csrWbus  = Decoupled(new CsrWriteBus)
      val mtvecCSR = Input(UInt(32.W))
      val mepcCSR  = Input(UInt(32.W))
    }
  )
  io.lsBus.ready := true.B
  val in = io.lsBus.bits

  // DNPC Bus
  val pcPlus4  = in.pc + 4.U(32.W)
  val pcAlu    = in.aluResult & ~1.U(32.W)
  val pcBranch = Mux(in.aluResult(0) ^ in.conSignals.branchNot, in.pcOffset, pcPlus4)
  val nextPc   = MuxLookup(in.conSignals.pcCon, pcPlus4)(
    Seq(
      ConFlags.PC_PLUS4.U(2.W)    -> pcPlus4,     // sequential
      ConFlags.PC_OFFSET_B.U(2.W) -> pcBranch,    // branch
      ConFlags.PC_OFFSET_J.U(2.W) -> in.pcOffset, // jal
      ConFlags.PC_ALU.U(2.W)      -> pcAlu        // jalr
    )
  )
  io.dnpcBus.bits.dnpc := Mux(in.conSignals.ecall, io.mtvecCSR, Mux(in.conSignals.mret, io.mepcCSR, nextPc))
  io.dnpcBus.valid := io.lsBus.valid

  // GPR Write Bus
  io.gprWbus.bits.rd   := in.rd
  io.gprWbus.bits.data := MuxLookup(in.conSignals.regCon, 0.U)(
    Seq(
      ConFlags.RC_ALU.U(3.W)   -> in.aluResult, // from ALU result
      ConFlags.RC_MEM.U(3.W)   -> in.memRdata,  // from memory read data
      ConFlags.RC_PC4.U(3.W)   -> pcPlus4,      // from pc + 4
      ConFlags.RC_AUIPC.U(3.W) -> in.pcOffset,  // from AUIPC result
      ConFlags.RC_CSR.U(3.W)   -> in.csrWdata   // from CSR data
    )
  )
  io.gprWbus.valid     := in.conSignals.regWen && io.lsBus.valid

  // CSR Write Bus
  io.csrWbus.bits.conSignals := in.conSignals
  io.csrWbus.bits.pc         := in.pc
  io.csrWbus.bits.addr       := in.csrAddr
  io.csrWbus.bits.data       := in.csrWdata
  io.csrWbus.valid           := in.conSignals.csrWen && io.lsBus.valid
}
