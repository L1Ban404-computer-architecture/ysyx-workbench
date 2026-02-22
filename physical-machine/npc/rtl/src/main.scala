import soc.npc
import soc.ysyx_25080230
import soc.perf

import chisel3._
import chisel3.util._
import _root_.circt.stage.ChiselStage

object Core extends App {
  ChiselStage.emitSystemVerilogFile(
    new npc,
    Array(
      "--target-dir",
      "./build/generate/",
      "--split-verilog"
    ),
    Array(
      "-disable-all-randomization",
      "-strip-debug-info",
      "-lowering-options=disallowLocalVariables"
    )
  )
}

object Soc extends App {
  ChiselStage.emitSystemVerilogFile(
    new ysyx_25080230,
    Array(
      "--target-dir",
      "./build/generate/",
      "--split-verilog"
    ),
    Array(
      "-disable-all-randomization",
      "-strip-debug-info",
      "-lowering-options=disallowLocalVariables"
    )
  )
}

object Perf extends App {
  ChiselStage.emitSystemVerilogFile(
    new perf,
    Array(
      "--target-dir",
      "./build/generate/",
      "--split-verilog"
    ),
    Array(
      "-disable-all-randomization",
      "-strip-debug-info",
      "-lowering-options=disallowLocalVariables"
    )
  )
}
