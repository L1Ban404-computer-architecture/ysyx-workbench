package core

import chisel3._
import chisel3.util._

class InstReadBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val pc   = Input(UInt(32.W))
    val inst = Output(UInt(32.W))
  })
  addResource("InstReadBox.v")
}

class Fetch extends Module {
  val io    = IO(new Bundle {
    val pcConBus = Input(new PcConBus)
    val instBus  = Output(new InstBus)
  })
  // PC register and update logic
  val pcReg = RegInit("h80000000".U(32.W))
  pcReg := MuxLookup(io.pcConBus.pc_sel, pcReg + 4.U(32.W))(
    Seq(
      1.U -> io.pcConBus.pc_offset, // branch/jal
      2.U -> io.pcConBus.pc_alu     // jalr
    )
  )

  // Instruction fetch
  val instReadBox = Module(new InstReadBox)
  instReadBox.io.pc   := pcReg
  io.instBus.inst     := instReadBox.io.inst
  io.instBus.pc       := pcReg
  io.instBus.pc_plus4 := pcReg + 4.U(32.W)
}
