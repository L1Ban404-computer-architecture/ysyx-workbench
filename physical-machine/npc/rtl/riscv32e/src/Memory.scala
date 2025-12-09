package rtl.riscv32e

import chisel3._
import chisel3.util._

class Memory extends Module {
  val io = IO(
    new Bundle {
      val execute   = Flipped(Decoupled(new ExecuteBus))
      val memoryBus = Decoupled(new MemoryBus)
    }
  )

  io.execute.ready   := true.B
  io.memoryBus.valid := io.execute.valid
  val in  = io.execute.bits
  val out = io.memoryBus.bits

  out.conSignals := in.conSignals
  out.aluResult  := in.aluResult
  out.pc         := in.pc
  out.pcOffset   := in.pcOffset
  out.rd         := in.rd
  out.csrWdata   := in.csrWdata
  out.csrAddr    := in.csrAddr

  val memReadBox = Module(new MemReadBox)
  memReadBox.io.byteCon  := in.conSignals.byteCon
  memReadBox.io.ren      := in.conSignals.memRen && io.execute.valid
  memReadBox.io.sign_sel := in.conSignals.signCon
  memReadBox.io.addr     := in.aluResult
  out.memRdata           := memReadBox.io.rdata
  val memWriteBox = Module(new MemWriteBox)
  memWriteBox.io.clk     := this.clock
  memWriteBox.io.wen     := in.conSignals.memWen && io.execute.valid
  memWriteBox.io.byteCon := in.conSignals.byteCon
  memWriteBox.io.addr    := in.aluResult
  memWriteBox.io.wdata   := in.rs2data
}
