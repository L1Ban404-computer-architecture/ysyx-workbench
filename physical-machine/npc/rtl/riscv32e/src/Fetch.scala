package rtl.riscv32e

import chisel3._
import chisel3.util._

class Fetch extends Module {
  val io = IO(new Bundle {
    val pc        = Flipped(Decoupled(new PcBus))
    val instFetch = Decoupled(new InstFetchBus)
  })

  // For the time being, think instFetch always works
  io.pc.ready        := true.B
  io.instFetch.valid := true.B

  // val instReadBox = Module(new InstReadBox)
  // instReadBox.io.ren     := !reset.asBool
  // instReadBox.io.pc      := io.pc.bits.pc
  // io.instFetch.bits.inst := instReadBox.io.inst
  val instMem = RegInit(VecInit(Seq.fill(256)(0.U(32.W))))
  io.instFetch.bits.inst := instMem(io.pc.bits.pc(9, 2))

  io.instFetch.bits.pc := io.pc.bits.pc
}
