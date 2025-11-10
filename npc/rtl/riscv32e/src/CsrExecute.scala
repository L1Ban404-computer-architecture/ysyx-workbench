package rtl.riscv32e

import chisel3._
import chisel3.util._

class CsrExecute extends Module {
  val io     = IO(new Bundle {
    val oldCsr     = Input(UInt(32.W))
    val zimm       = Input(UInt(5.W))
    val rs1data    = Input(UInt(32.W))
    val conSignals = Input(new ConSignals)
    val newCsr     = Output(UInt(32.W))
  })
  val zimmSE = Cat(io.zimm, Fill(27, io.zimm(4)))
  val data   = Mux(io.conSignals.csrDataSel, io.rs1data, zimmSE)
  io.newCsr := Mux1H(
    Seq(
      io.conSignals.csrFunctSel(0) -> (io.oldCsr & (~data)),
      io.conSignals.csrFunctSel(1) -> (io.oldCsr | data),
      io.conSignals.csrFunctSel(2) -> data
    )
  )
}
