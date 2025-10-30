package rtl.riscv32e

import chisel3._
import chisel3.util._

class InstReadBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val pc   = Input(UInt(32.W))
    val ren  = Input(Bool())
    val inst = Output(UInt(32.W))
  })
  addResource("InstReadBox.v")
}

class PcUpdateBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val clock = Input(Clock())
    val pc    = Input(UInt(32.W))
  })
  addResource("PcUpdateBox.v")
}

class Fetch extends Module {
  val io = IO(new Bundle {
    val pcOffset   = Input(UInt(32.W))     // target pc from pc + offset
    val aluResult  = Input(UInt(32.W))     // target pc from ALU
    val conSignals = Input(new ConSignals) // PC select signal
    val inst       = Output(UInt(32.W))    // instruction
    val pc         = Output(UInt(32.W))    // current pc
    val pcPlus4    = Output(UInt(32.W))    // pc + 4
  })

  // PC register and update logic
  val pcReg = RegInit("h80000000".U(32.W))
  io.pc      := pcReg
  io.pcPlus4 := pcReg + 4.U(32.W)
  val pcAlu       = io.aluResult & ~1.U(32.W)
  // val branchTaken = io.aluResult(0) ^ io.conSignals.branchNot && (io.conSignals.pcCon === ConFlags.PC_OFFSET_B.U(2.W))
  val branchTaken = io.aluResult(0) && (io.conSignals.pcCon === ConFlags.PC_OFFSET_B.U(2.W))
  val pcCon       = Mux(branchTaken.asBool, ConFlags.PC_OFFSET_B.U(2.W), io.conSignals.pcCon)

  pcReg := MuxLookup(pcCon, io.pcPlus4)(
    Seq(
      ConFlags.PC_PLUS4.U(2.W)    -> io.pcPlus4,                                       // sequential
      ConFlags.PC_OFFSET_B.U(2.W) -> Mux(branchTaken.asBool, io.pcOffset, io.pcPlus4), // branch
      ConFlags.PC_OFFSET_J.U(2.W) -> io.pcOffset,                                      // jal
      ConFlags.PC_ALU.U(2.W)      -> pcAlu                                             // jalr
    )
  )

  // Instruction fetch
  val instReadBox = Module(new InstReadBox)
  instReadBox.io.ren := !reset.asBool
  instReadBox.io.pc  := pcReg
  io.inst            := instReadBox.io.inst

  // Connect PcUpdateBox to sync PC to cpu.cpp
  val pcUpdateBox = Module(new PcUpdateBox)
  pcUpdateBox.io.clock := clock
  pcUpdateBox.io.pc    := pcReg
}
