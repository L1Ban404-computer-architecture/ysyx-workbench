package rtl.riscv32e

import chisel3._
import chisel3.util._
import chisel3.util.experimental.decode._

class FinishBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val finish = Input(Bool())
    val ret    = Input(UInt(32.W))
  })
  addResource("FinishBox.v")
}

class InvalidInstBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val clock   = Input(Clock())
    val invFlag = Input(Bool())
    val reset   = Input(Bool())
  })
  addResource("InvalidInstBox.v")
}

class GprUpdateBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val regs = Input(Vec(32, UInt(32.W)))
  })
  addResource("GprUpdateBox.v")
}

class GPRsFile extends Module {
  val io   = IO(
    new Bundle {
      val rs1     = Input(UInt(5.W))   // source register 1 address
      val rs2     = Input(UInt(5.W))   // source register 2 address
      val waddr   = Input(UInt(5.W))   // destination register address
      val wdata   = Input(UInt(32.W))  // data to write back to register file
      val wen     = Input(Bool())      // write enable
      val rs1data = Output(UInt(32.W)) // value of source register 1
      val rs2data = Output(UInt(32.W)) // value of source register 2
      val a0      = Output(UInt(32.W)) // register x10 (a0)
    }
  )
  // Registers initialization
  val regs = RegInit(VecInit(Seq.fill(32)(0.U(32.W))))
  // Registers read
  io.rs1data := Mux(io.rs1 === 0.U, 0.U, regs(io.rs1))
  io.rs2data := Mux(io.rs2 === 0.U, 0.U, regs(io.rs2))
  // Registers write
  when(io.wen) {
    regs(io.waddr) := io.wdata
  }
  io.a0      := regs(10) // a0 is x10

  val cpuGprUpdate = Module(new GprUpdateBox)
  cpuGprUpdate.io.regs := regs
}

class CSRsFile extends Module {
  val io = IO(
    new Bundle {
      val rs1     = Input(UInt(5.W))   // source register 1 address
      val rs2     = Input(UInt(5.W))   // source register 2 address
      val waddr   = Input(UInt(5.W))   // destination register address
      val wdata   = Input(UInt(32.W))  // data to write back to register file
      val wen     = Input(Bool())      // write enable
      val rs1data = Output(UInt(32.W)) // value of source register 1
      val rs2data = Output(UInt(32.W)) // value of source register 2
      val a0      = Output(UInt(32.W)) // register x10 (a0)
    }
  )
}
class Decoder  extends Module {
  val io = IO(
    new Bundle {
      val inst       = Input(UInt(32.W))
      val regWdata   = Input(UInt(32.W))
      val conSignals = Output(new ConSignals)
      val imm        = Output(UInt(32.W))
      val rs1data    = Output(UInt(32.W))
      val rs2data    = Output(UInt(32.W))
    }
  )

  val allPossibleInst = DecoderTable.instructionPatterns
  val decodeTable     = new DecodeTable(allPossibleInst, Seq(DecoderEntryField))
  val decodeResult    = decodeTable.decode(io.inst)
  io.conSignals := decodeResult(DecoderEntryField) // Immediate generation
  val immI = Cat(Fill(20, io.inst(31)), io.inst(31, 20))
  val immS = Cat(Fill(20, io.inst(31)), io.inst(31, 25), io.inst(11, 7))
  val immB = Cat(
    Fill(19, io.inst(31)),
    io.inst(31),
    io.inst(7),
    io.inst(30, 25),
    io.inst(11, 8),
    0.U(1.W)
  )
  val immU = Cat(io.inst(31, 12), Fill(12, 0.U))
  val immJ = Cat(
    Fill(11, io.inst(31)),
    io.inst(31),
    io.inst(19, 12),
    io.inst(20),
    io.inst(30, 21),
    0.U(1.W)
  )
  io.imm := MuxLookup(io.conSignals.immCon, immI)(
    Seq(
      ConFlags.IMM_I.U(5.W) -> immI,
      ConFlags.IMM_S.U(5.W) -> immS,
      ConFlags.IMM_B.U(5.W) -> immB,
      ConFlags.IMM_U.U(5.W) -> immU,
      ConFlags.IMM_J.U(5.W) -> immJ
    )
  )

  val gprsFile = Module(new GPRsFile())
  gprsFile.io.rs1   := io.inst(19, 15)
  gprsFile.io.rs2   := io.inst(24, 20)
  gprsFile.io.waddr := io.inst(11, 7)
  gprsFile.io.wdata := io.regWdata
  gprsFile.io.wen   := io.conSignals.regWen
  io.rs1data        := gprsFile.io.rs1data
  io.rs2data        := gprsFile.io.rs2data

  val finBox = Module(new FinishBox)
  finBox.io.finish := (io.inst === "h00100073".U) // ebreak
  finBox.io.ret    := gprsFile.io.a0              // a0 is x10

  val invalidInstBox = Module(new InvalidInstBox)
  invalidInstBox.io.clock   := clock
  invalidInstBox.io.reset   := reset
  invalidInstBox.io.invFlag := io.conSignals.invalidInst
}
