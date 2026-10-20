// SPDX-License-Identifier: Apache-2.0
package riscv

import chisel3._
import circt.stage.ChiselStage
import java.nio.file.{Files, Path}

/** Expose the combinational units and CSR commit boundary to the equivalence test. */
class UnitHarness(rve: Boolean) extends Module {
  val io = IO(new Bundle {
    val instr = Input(UInt(32.W))
    val decoded = Output(new Decoded)
    val a = Input(UInt(32.W))
    val b = Input(UInt(32.W))
    val aluOp = Input(AluOp())
    val branchOp = Input(BranchOp())
    val target = Input(UInt(32.W))
    val aluResult = Output(UInt(32.W))
    val branchTaken = Output(Bool())
    val branchTarget = Output(UInt(32.W))
    val csrReadIndex = Input(CsrIndex())
    val csrReadData = Output(UInt(32.W))
    val csrCommit = Input(new CsrCommit)
    val csrNext = Output(new CsrState)
    val mtvec = Output(UInt(32.W))
    val mepc = Output(UInt(32.W))
  })
  val decoder = Module(new Decode(rve))
  decoder.io.instr := io.instr
  io.decoded := decoder.io.decoded
  io.aluResult := Datapath.alu(io.aluOp, io.a, io.b)
  io.branchTaken := Datapath.branchTaken(io.branchOp, io.a, io.b)
  io.branchTarget := Datapath.branchTarget(io.branchOp, io.target)
  val csr = Module(new CsrFile)
  csr.io.readIndex := io.csrReadIndex
  csr.io.commit := io.csrCommit
  io.csrReadData := csr.io.readData
  io.csrNext := csr.io.nextState
  io.mtvec := csr.io.mtvec
  io.mepc := csr.io.mepc
}

object UnitGenerate extends App {
  require(args.length == 2, "usage: UnitGenerate OUTPUT_DIRECTORY RVE")
  val directory = Path.of(args(0))
  Files.createDirectories(directory)
  Files.writeString(directory.resolve("UnitHarness.sv"),
    ChiselStage.emitSystemVerilog(new UnitHarness(args(1) == "1"),
      firtoolOpts = Array("-disable-all-randomization", "-strip-debug-info",
        "--default-layer-specialization=disable")))
}

object CoreGenerate extends App {
  require(args.length == 2, "usage: CoreGenerate OUTPUT_DIRECTORY RVE")
  val directory = Path.of(args(0))
  Files.createDirectories(directory)
  Files.writeString(directory.resolve("RiscvCore.sv"),
    ChiselStage.emitSystemVerilog(new RiscvCore(args(1) == "1"),
      firtoolOpts = Array("-disable-all-randomization", "-strip-debug-info",
        "--default-layer-specialization=disable")))
}
