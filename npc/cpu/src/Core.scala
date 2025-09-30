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
  decode.io.instBus    := fetch.io.instBus
  // Connect Fetch and Execute
  fetch.io.pcConBus    := execute.io.pcConBus
  // Connect Fetch and WriteBack
  writeback.io.instBus := fetch.io.instBus

  // Connect Decode and Execute
  execute.io.aluConBus     := decode.io.aluConBus
  // Connect Decode and Memory
  memory.io.memConBus      := decode.io.memConBus
  // Connect Decode and WriteBack
  writeback.io.wBackConBus := decode.io.wBackConBus
  decode.io.wBackDataBus   := writeback.io.wBackDataBus

  // Connect Execute and Memory
  memory.io.resultBus    := execute.io.resultBus
  // Connect Execute and WriteBack
  writeback.io.resultBus := execute.io.resultBus

  // Connect Memory and WriteBack
  writeback.io.memRead := memory.io.rdata
}
