package rtl.riscv32e.Unit

import chisel3._
import chisel3.util._
import rtl.riscv32e.RegsFile.PcMes

class InstReadBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val pc   = Input(UInt(32.W))
    val ren  = Input(Bool())
    val inst = Output(UInt(32.W))
  })
  addResource("InstReadBox.v")
}

class Fetch extends Module {
  val io = IO(new Bundle {
    val in         = Flipped(Decoupled(new PcMes))
    val pcOffset   = Input(UInt(32.W))     // target pc from pc + offset
    val aluResult  = Input(UInt(32.W))     // target pc from ALU
    val conSignals = Input(new ConSignals) // PC select signal
    val mtvecCSR   = Input(UInt(32.W))     // CSR data for ecall
    val mepcCSR    = Input(UInt(32.W))     // CSR data for mret
    val inst       = Output(UInt(32.W))    // instruction
    val pc         = Output(UInt(32.W))    // current pc
  })

  // Instruction fetch
  val instReadBox = Module(new InstReadBox)
  instReadBox.io.ren := !reset.asBool
  instReadBox.io.pc  := io.in.bits.pc
  io.inst            := instReadBox.io.inst

  io.in.ready := true.B
  io.pc       := io.in.bits.pc
}
