package riscv

import circt.stage.ChiselStage
import java.nio.file.{Files, Paths}
import scala.sys.process._

object Generate extends App {
  require(args.length == 2, "usage: core.run OUTPUT_DIRECTORY RVE(0|1)")
  require(Set("0", "1").contains(args(1)), "RVE must be 0 or 1")
  val directory = Paths.get(args(0)).toAbsolutePath
  val rtl = directory.resolve("rtl")
  Files.createDirectories(rtl)
  val verilog = ChiselStage.emitSystemVerilog(new RiscvSystem(args(1) == "1"),
    firtoolOpts = Array("-disable-all-randomization", "-strip-debug-info",
      "--default-layer-specialization=enable", "--verification-flavor=sva"))
  Files.writeString(rtl.resolve("RiscvSystem.sv"), verilog)
  val formalCache = ChiselStage.emitSystemVerilog(new ICache(blockBytes = 8) {
    override def desiredName = "ChiselICacheFormal"
  }, firtoolOpts = Array("-disable-all-randomization", "-strip-debug-info",
    "--default-layer-specialization=enable", "--verification-flavor=sva"))
  Files.writeString(rtl.resolve("ChiselICacheFormal.sv"), formalCache)
  val result = Process(Seq("python3", "scripts/wrappers.py", directory.toString)).!
  require(result == 0, "compatibility wrapper generation failed")
}
