package rtl.riscv32e.Unit

import chisel3._
import chisel3.util._

class WriteBackMes extends Bundle {
  val dnpc = UInt(32.W)
}

class WriteBack extends Module {
  val io = IO(
    new Bundle {
      val conSignals = Input(new ConSignals)
      val pcPlus4    = Input(UInt(32.W))
      val aluResult  = Input(UInt(32.W))
      val pcOffset   = Input(UInt(32.W))
      val memRdata   = Input(UInt(32.W))
      val csrData    = Input(UInt(32.W))
      val mtvecCSR   = Input(UInt(32.W))
      val mepcCSR    = Input(UInt(32.W))
      val regWdata   = Output(UInt(32.W))
      val out        = Decoupled(new WriteBackMes)
    }
  )

  val pcAlu       = io.aluResult & ~1.U(32.W)
  val branchTaken = io.aluResult(0) ^ io.conSignals.branchNot

  val nextPc = MuxLookup(io.conSignals.pcCon, io.pcPlus4)(
    Seq(
      ConFlags.PC_PLUS4.U(2.W)    -> io.pcPlus4,                                       // sequential
      ConFlags.PC_OFFSET_B.U(2.W) -> Mux(branchTaken.asBool, io.pcOffset, io.pcPlus4), // branch
      ConFlags.PC_OFFSET_J.U(2.W) -> io.pcOffset,                                      // jal
      ConFlags.PC_ALU.U(2.W)      -> pcAlu                                             // jalr
    )
  )
  io.out.bits.dnpc := Mux(io.conSignals.ecall, io.mtvecCSR, Mux(io.conSignals.mret, io.mepcCSR, nextPc))
  io.out.valid := true.B

  io.regWdata := MuxLookup(io.conSignals.regCon, 0.U)(
    Seq(
      ConFlags.RC_ALU.U(3.W)   -> io.aluResult, // from ALU result
      ConFlags.RC_MEM.U(3.W)   -> io.memRdata,  // from memory read data
      ConFlags.RC_PC4.U(3.W)   -> io.pcPlus4,   // from pc + 4
      ConFlags.RC_AUIPC.U(3.W) -> io.pcOffset,  // from AUIPC result
      ConFlags.RC_CSR.U(3.W)   -> io.csrData    // from CSR data
    )
  )
}
