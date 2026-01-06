package rtl.riscv32e.soc

import chisel3._
import chisel3.util._

class MemBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val clock = Input(Clock())
    val reset = Input(Bool())
    val bus = Flipped(new AXI4LiteBus)
  })
  addResource("MemBox.v")
}
