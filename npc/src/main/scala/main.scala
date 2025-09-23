import core.NPC

import chisel3._
import chisel3.util._
import _root_.circt.stage.ChiselStage

object main extends App {
  ChiselStage.emitSystemVerilogFile(
    new NPC,
    Array(
      "--target-dir",
      "./build/generate/",
      "--split-verilog"
    ),
    Array(
      "-disable-all-randomization",
      "-strip-debug-info",
      "-default-layer-specialization=enable"
    )
  )
}
