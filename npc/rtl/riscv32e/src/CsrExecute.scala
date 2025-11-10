package rtl.riscv32e

import chisel3._
import chisel3.util._

class CsrExecute extends Module {
  val io               = IO(new Bundle {
    val oldCsr     = Input(UInt(32.W))
    val zimm       = Input(UInt(5.W))
    val rs1data    = Input(UInt(32.W))
    val conSignals = Input(new ConSignals)
    val newCsr     = Output(UInt(32.W))
  })
  io.newCsr := MuxLookup(io.conSignals.immCon, 0.U)(
    Seq(
      ConFlags.IMM_I.U(5.W) -> immI,
      ConFlags.IMM_S.U(5.W) -> immS,
      ConFlags.IMM_B.U(5.W) -> immB,
      ConFlags.IMM_U.U(5.W) -> immU,
      ConFlags.IMM_J.U(5.W) -> immJ
    )
  )
  // Sign extend zimm (5 bits) to 32 bits
  val zimmSignExtended = Cat(io.zimm, Fill(27, io.zimm(4)))
  val data             = Mux(io.conSignals.csrDataSel, io.rs1data, zimmSE)
}
