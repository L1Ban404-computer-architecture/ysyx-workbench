package core

import chisel3._
import chisel3.util._

class WriteBack extends Module {
  val io = IO(
    new Bundle {
      val instBus      = Input(new InstBus)     // Instruction bus from Fetch stage
      val resultBus    = Input(new ResultBus)   // Write-back data bus from Execute stage
      val memRead      = Input(UInt(32.W))      // Data read from memory
      val wBackConBus  = Input(new RegBackBus)  // Write-back control signal
      val wBackDataBus = Output(new RegBackBus) // data to write back to register file
    }
  )
  io.wBackDataBus.wdata := MuxLookup(io.wBackConBus.reg_sel, 0.U)(
    Seq(
      0.U -> io.resultBus.aluResult,  // from ALU result
      1.U -> io.memRead,              // from memory read data
      2.U -> io.instBus.pc_plus4,     // from pc + 4
      3.U -> io.resultBus.auipcResult // from AUIPC result
    )
  )
  io.wBackDataBus.wen := io.wBackConBus.wen
  io.wBackDataBus.waddr   := io.wBackConBus.waddr
  io.wBackDataBus.reg_sel := DontCare
}
