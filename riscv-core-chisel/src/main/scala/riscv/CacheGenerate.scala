// SPDX-License-Identifier: Apache-2.0
package riscv

import circt.stage.ChiselStage
import java.nio.file.{Files, Paths}

/** Independent cache specializations for the protocol and replacement matrix. */
object CacheGenerate extends App {
  require(args.length == 5, "usage: CacheGenerate OUTPUT BLOCK_BYTES SETS WAYS POLICY")
  val output = Paths.get(args(0)).toAbsolutePath
  Files.createDirectories(output.getParent)
  val verilog = ChiselStage.emitSystemVerilog(new ICache(
    blockBytes = args(1).toInt, setCount = args(2).toInt, wayCount = args(3).toInt,
    replacement = args(4)) {
    override def desiredName = "CacheTest"
  }, firtoolOpts = Array("-disable-all-randomization", "-strip-debug-info",
    "--default-layer-specialization=enable", "--verification-flavor=sva"))
  Files.writeString(output, verilog)
}
