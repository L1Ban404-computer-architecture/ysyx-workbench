package rtl.riscv32e

import chisel3._
import chisel3.util._
import rtl.riscv32e.Unit._

class Core extends Module {

  // Instantiate 5 modules respectively
  val fetch     = Module(new Fetch)
  val decode    = Module(new Decoder)
  val execute   = Module(new Execute)
  val memory    = Module(new Memory)
  val writeback = Module(new WriteBack)

  fetch.io.conSignals     := decode.io.conSignals
  fetch.io.mtvecCSR       := decode.io.mtvecCSR
  fetch.io.mepcCSR        := decode.io.mepcCSR
  fetch.io.aluResult      := execute.io.aluResult
  fetch.io.pcOffset       := execute.io.pcOffset
  decode.io.inst          := fetch.io.inst
  decode.io.gprWdata      := writeback.io.regWdata
  decode.io.csrWdata      := execute.io.csrWdata
  decode.io.pc            := fetch.io.pc
  execute.io.conSignals   := decode.io.conSignals
  execute.io.csrdata      := decode.io.csrdata
  execute.io.zimm         := decode.io.zimm
  execute.io.pc           := fetch.io.pc
  execute.io.rs1data      := decode.io.rs1data
  execute.io.rs2data      := decode.io.rs2data
  execute.io.imm          := decode.io.imm
  memory.io.conSignals    := decode.io.conSignals
  memory.io.aluResult     := execute.io.aluResult
  memory.io.rs2data       := decode.io.rs2data
  writeback.io.conSignals := decode.io.conSignals
  writeback.io.csrData    := decode.io.csrdata
  writeback.io.pcPlus4    := fetch.io.pcPlus4
  writeback.io.aluResult  := execute.io.aluResult
  writeback.io.pcOffset   := execute.io.pcOffset
  writeback.io.memRdata   := memory.io.memRdata
}
