package core

import chisel3._
import chisel3.util._

class Core extends Module {

  // Instantiate 5 modules respectively
  val fetch     = Module(new Fetch)
  val decode    = Module(new Decode)
  val execute   = Module(new Execute)
  val memory    = Module(new Memory)
  val writeback = Module(new WriteBack)

  // Connect Fetch and Decode
  decode.io.instruction := fetch.io.instruction
  // Connect Fetch and Memory
  fetch.io.data_addr1   := memory.io.inst
  memory.io.addr_inst   := fetch.io.addr_inst
  // Connect Fetch and WriteBack
  fetch.io.pc           := writeback.io.pc

  // Connect Decode and Execute
  execute.io.operand_a := decode.io.operand_a
  execute.io.operand_b := decode.io.operand_b
  execute.io.alu_op    := decode.io.alu_op
  // Connect Decode and Memory
  memory.io.wen        := decode.io.mem_wen
  memory.io.byte_sel   := decode.io.byte_sel
  memory.io.sign_sel   := decode.io.sign_sel
  // Connect Decode and WriteBack
  decode.io.pc         := writeback.io.pc
  decode.io.rsc1       := writeback.io.rsc1
  decode.io.rsc2       := writeback.io.rsc2
  writeback.io.reg_wen := decode.io.reg_wen
  writeback.io.reg_sel := decode.io.reg_sel
  writeback.io.pc_sel  := decode.io.pc_sel
  writeback.io.rs1     := decode.io.rs1
  writeback.io.rs2     := decode.io.rs2
  writeback.io.rd      := decode.io.rd
  writeback.io.finish  := decode.io.finish

  // Connect Execute and Memory
  memory.io.addr          := execute.io.alu_result
  // Connect Execute and WriteBack
  writeback.io.alu_result := execute.io.alu_result

  // Connect Memory and WriteBack
  memory.io.wdata        := writeback.io.rsc2
  writeback.io.mem_rdata := memory.io.rdata
}
