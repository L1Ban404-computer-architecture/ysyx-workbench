package rtl.riscv32e

import chisel3._
import chisel3.util._

class Fetch extends Module {
  val io = IO(new Bundle {
    val pc        = Flipped(Decoupled(new PcBus))
    val instFetch = Decoupled(new InstFetchBus)
  })

  // 通常情况下内存需要支持pipline读写，但这里为了实现多周期而非流水线，
  // 假设内存在读出的那个周期不能被访问
  val fetch_idle :: fetch_wait :: Nil = Enum(2)
  val fetchState                      = RegInit(fetch_idle)

  io.pc.ready := true.B

  val instReadBox = Module(new InstReadBox)
  instReadBox.io.clock   := this.clock
  instReadBox.io.reset   := this.reset.asBool
  instReadBox.io.pc      := io.pc.bits.pc
  instReadBox.io.pcValid := fetchState === fetch_idle && io.pc.valid
  io.instFetch.bits.inst := instReadBox.io.inst
  io.instFetch.valid     := instReadBox.io.instValid
  when(fetchState === fetch_idle && io.pc.valid) {
    fetchState := fetch_wait
  }.elsewhen(fetchState === fetch_wait && instReadBox.io.instValid) {
    fetchState := fetch_idle
  }

  io.instFetch.bits.pc := io.pc.bits.pc
}
