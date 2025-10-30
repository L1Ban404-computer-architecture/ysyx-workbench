package rtl.riscv32e

import chisel3._
import chisel3.util._

class WriteBack extends Module {
  val io = IO(
    new Bundle {
      val conSignals = Input(new ConSignals)
      val pcPlus4    = Input(UInt(32.W))
      val aluResult  = Input(UInt(32.W))
      val pcOffset   = Input(UInt(32.W))
      val memRdata   = Input(UInt(32.W))
      val regWdata   = Output(UInt(32.W))
    }
  )
  io.regWdata := MuxLookup(io.conSignals.regCon, 0.U)(
    Seq(
      ConFlags.RC_ALU.U(2.W)   -> io.aluResult, // from ALU result
      ConFlags.RC_MEM.U(2.W)   -> io.memRdata,  // from memory read data
      ConFlags.RC_PC4.U(2.W)   -> io.pcPlus4,   // from pc + 4
      ConFlags.RC_AUIPC.U(2.W) -> io.pcOffset   // from AUIPC result
    )
  )
}
