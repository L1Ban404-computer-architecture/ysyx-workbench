package rtl.riscv32e.soc
import chisel3._
import chisel3.util._

// class UART extends Module {
//   val io = IO(new Bundle {
//     val bus = Flipped(new AXI4LiteBus)
//   })
//   val addrWaitValid :: dataWaitValid :: backWaitReady :: Nil = Enum(3)

//   val state = RegInit(addrWaitValid)
//   when(io.bus.aw.fire) {
//     assert(io.bus.aw.bits.addr === 0x10000000.U, "UART only supports address 0x10000000")
//     state := dataWaitValid
//   }.elsewhen(io.bus.w.fire) {
//     state := backWaitReady
//   }.elsewhen(io.bus.b.fire) {
//     state := addrWaitValid
//   }
//   io.bus.ar.ready := false.B
//   io.bus.r.valid := false.B
//   io.bus.r.bits.data := 0.U
//   io.bus.aw.ready := (state === addrWaitValid)
//   io.bus.w.ready := (state === dataWaitValid)
//   io.bus.b.valid := (state === backWaitReady)

//   val printData = io.bus.w.bits.data(7, 0)
//   when(io.bus.w.fire) {
//     printf("%c", printData)
//   }

//   val devUpdateBox = Module(new DevUpdateBox)
//   devUpdateBox.io.clock := clock
//   devUpdateBox.io.reset := reset.asBool
//   devUpdateBox.io.devType := 1.U
//   devUpdateBox.io.devReadWrite := io.bus.w.fire.asUInt
//   devUpdateBox.io.devAddr := 0x10000000.U
//   devUpdateBox.io.devData := printData
// }
