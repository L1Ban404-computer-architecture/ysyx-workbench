package rtl.riscv32e.soc

import chisel3._
import chisel3.util._

// class MemBox extends BlackBox with HasBlackBoxResource {
//   val io = IO(new Bundle {
//     val clock = Input(Clock())
//     val reset = Input(Bool())
//     val bus = Flipped(new AXI4LiteBus)
//   })
//   addResource("MemBox.v")
// }

// class DevUpdateBox extends BlackBox with HasBlackBoxResource {
//   val io = IO(new Bundle {
//     val clock = Input(Clock())
//     val reset = Input(Bool())
//     val devType = Input(UInt(32.W))
//     val devReadWrite = Input(UInt(32.W))
//     val devAddr = Input(UInt(32.W))
//     val devData = Input(UInt(32.W))
//   })
//   addResource("DevUpdateBox.v")
// }
