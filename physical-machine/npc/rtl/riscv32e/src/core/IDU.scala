package rtl.riscv32e.core

import chisel3._
import chisel3.util._
import chisel3.util.experimental.decode._
import rtl.riscv32e.core.{FinishBox, InvalidInstBox}
import rtl.riscv32e.core.{ConFlags, DecoderEntryField, DecoderTable}
import rtl.riscv32e.core.{CsrReadBus, GprReadBus, IDBus, IFBus}

class IDU extends Module {
  val io = IO(
    new Bundle {

      val ifBus = Flipped(Decoupled(new IFBus))
      val idBus = Decoupled(new IDBus)
      val gprRead = Flipped(new GprReadBus)
      val csrRead = Flipped(new CsrReadBus)
    }
  )

  io.ifBus.ready := io.idBus.ready
  io.idBus.valid := io.ifBus.valid

  val inst = io.ifBus.bits.inst
  val out = io.idBus.bits

  out.pc := io.ifBus.bits.pc
  out.rd := inst(11, 7)
  out.csrAddr := inst(31, 20)

  // Decode
  val allPossibleInst = DecoderTable.instructionPatterns
  val decodeTable = new DecodeTable(allPossibleInst, Seq(DecoderEntryField))
  val decodeResult = decodeTable.decode(inst)
  out.conSignals := decodeResult(DecoderEntryField) // Immediate generation

  // Immediate Generation
  val immI = Cat(Fill(20, inst(31)), inst(31, 20))
  val immS = Cat(Fill(20, inst(31)), inst(31, 25), inst(11, 7))
  val immB = Cat(
    Fill(19, inst(31)),
    inst(31),
    inst(7),
    inst(30, 25),
    inst(11, 8),
    0.U(1.W)
  )
  val immU = Cat(inst(31, 12), Fill(12, 0.U))
  val immJ = Cat(
    Fill(11, inst(31)),
    inst(31),
    inst(19, 12),
    inst(20),
    inst(30, 21),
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
  io.gprRead.rs1 := inst(19, 15)
  io.gprRead.rs2 := inst(24, 20)
  out.rs1data := io.gprRead.gpr1
  out.rs2data := io.gprRead.gpr2

  // Zimm and CSR Read
  out.zimm := inst(19, 15)
  io.csrRead.addr := inst(31, 20)
  out.csrdata := io.csrRead.data

  val finBox = Module(new FinishBox)
  finBox.io.finish := (inst === "h00100073".U) && io.ifBus.valid // ebreak
  val invalidInstBox = Module(new InvalidInstBox)
  invalidInstBox.io.clock := clock
  invalidInstBox.io.reset := reset
  invalidInstBox.io.invFlag := out.conSignals.invalidInst && io.ifBus.valid
}
