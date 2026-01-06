package rtl.riscv32e.soc

import chisel3._
import chisel3.util._

/*============= memory access =============*/
class MemBoxIO extends AXI4LiteBus {
  val clock = Input(Clock())
  val reset = Input(Bool())
}

class MemBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new MemBoxIO)
  addResource("MemBox.v")
}
