package rtl.riscv32e

import chisel3._
import chisel3.util._
import chisel3.util.experimental.decode._

class Decoder extends Module {
  val io = IO(
    new Bundle {
      val instFetch = Flipped(Decoupled(new InstFetchBus))
      val decode    = Decoupled(new DecodeBus)
      val gprRead   = Flipped(new GprReadBus)
      val csrRead   = Flipped(new CsrReadBus)
    }
  )

  io.instFetch.ready := true.B
  io.decode.valid    := io.instFetch.valid

  val in  = io.instFetch.bits
  val out = io.decode.bits

  out.pc      := in.pc
  out.rd      := in.inst(11, 7)
  out.csrAddr := in.inst(31, 20)

  // Decode
  val allPossibleInst = DecoderTable.instructionPatterns
  val decodeTable     = new DecodeTable(allPossibleInst, Seq(DecoderEntryField))
  val decodeResult    = decodeTable.decode(in.inst)
  out.conSignals := decodeResult(DecoderEntryField) // Immediate generation

  // Immediate Generation
  val immI = Cat(Fill(20, in.inst(31)), in.inst(31, 20))
  val immS = Cat(Fill(20, in.inst(31)), in.inst(31, 25), in.inst(11, 7))
  val immB = Cat(
    Fill(19, in.inst(31)),
    in.inst(31),
    in.inst(7),
    in.inst(30, 25),
    in.inst(11, 8),
    0.U(1.W)
  )
  val immU = Cat(in.inst(31, 12), Fill(12, 0.U))
  val immJ = Cat(
    Fill(11, in.inst(31)),
    in.inst(31),
    in.inst(19, 12),
    in.inst(20),
    in.inst(30, 21),
    0.U(1.W)
  )
  out.imm := MuxLookup(out.conSignals.immCon, 0.U)(
    Seq(
      ConFlags.IMM_I.U(5.W) -> immI,
      ConFlags.IMM_S.U(5.W) -> immS,
      ConFlags.IMM_B.U(5.W) -> immB,
      ConFlags.IMM_U.U(5.W) -> immU,
      ConFlags.IMM_J.U(5.W) -> immJ
    )
  )

  // GPRs Read
  io.gprRead.rs1 := in.inst(19, 15)
  io.gprRead.rs2 := in.inst(24, 20)
  out.rs1data    := io.gprRead.gpr1
  out.rs2data    := io.gprRead.gpr2

  // Zimm and CSR Read
  out.zimm        := in.inst(19, 15)
  io.csrRead.addr := in.inst(31, 20)
  out.csrdata     := io.csrRead.data

  val finBox = Module(new FinishBox)
  finBox.io.finish := (in.inst === "h00100073".U) && io.instFetch.valid // ebreak
  val invalidInstBox = Module(new InvalidInstBox)
  invalidInstBox.io.clock   := clock
  invalidInstBox.io.reset   := reset
  invalidInstBox.io.invFlag := out.conSignals.invalidInst && io.instFetch.valid
}
