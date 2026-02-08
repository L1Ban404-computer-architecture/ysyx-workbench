package rtl.riscv32e.core

import chisel3._
import chisel3.util._

class ExcpU extends Module {
  val io = IO(new Bundle {
    val lsuExcpBus = Flipped(Decoupled(new ExcpBus))
  })
  io.lsuExcpBus.ready := true.B

  val excpBox = Module(new ExcpBox)
  excpBox.io.excpBux.valid := io.lsuExcpBus.valid
  excpBox.io.excpBux.bits := io.lsuExcpBus.bits
}
