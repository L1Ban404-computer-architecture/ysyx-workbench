package rtl.riscv32e.core

import chisel3._
import chisel3.util._

class ExcpU extends Module {
  val io = IO(new Bundle {
    val ifExcpBus = Flipped(Decoupled(new ExcpBus))
    val lsuExcpBus = Flipped(Decoupled(new ExcpBus))
  })
  io.ifExcpBus.ready := true.B
  io.lsuExcpBus.ready := true.B

  val excpBox = Module(new ExcpBox)
  excpBox.io.excpBux.valid := Mux(io.ifExcpBus.valid, io.ifExcpBus.valid, io.lsuExcpBus.valid)
  excpBox.io.excpBux.bits := Mux(io.ifExcpBus.valid, io.ifExcpBus.bits, io.lsuExcpBus.bits)
}
