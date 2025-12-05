package rtl.riscv32e.Unit

import chisel3._
import chisel3.util._

class MemReadBox  extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val byteCon  = Input(UInt(2.W))
    val ren      = Input(Bool())
    val sign_sel = Input(Bool())
    val addr     = Input(UInt(32.W))
    val rdata    = Output(UInt(32.W))
  })
  addResource("MemReadBox.v")
}
class MemWriteBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val clk     = Input(Clock())
    val wen     = Input(Bool())
    val byteCon = Input(UInt(2.W))
    val addr    = Input(UInt(32.W))
    val wdata   = Input(UInt(32.W))
  })
  addResource("MemWriteBox.v")
}

class Memory extends Module {
  val io          = IO(
    new Bundle {
      val conSignals = Input(new ConSignals)
      val rs2data    = Input(UInt(32.W))
      val aluResult  = Input(UInt(32.W))
      val memRdata   = Output(UInt(32.W))
    }
  )
  val memReadBox  = Module(new MemReadBox)
  val memWriteBox = Module(new MemWriteBox)
  memReadBox.io.byteCon  := io.conSignals.byteCon
  memReadBox.io.ren      := io.conSignals.memRen
  memReadBox.io.sign_sel := io.conSignals.signCon
  memReadBox.io.addr     := io.aluResult
  io.memRdata            := memReadBox.io.rdata

  memWriteBox.io.clk     := this.clock
  memWriteBox.io.wen     := io.conSignals.memWen
  memWriteBox.io.byteCon := io.conSignals.byteCon
  memWriteBox.io.addr    := io.aluResult
  memWriteBox.io.wdata   := io.rs2data
}
