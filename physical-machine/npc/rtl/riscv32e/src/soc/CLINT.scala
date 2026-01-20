package rtl.riscv32e.soc
import chisel3._
import chisel3.util._

class CLINT extends Module {
  val io = IO(new Bundle {
    val bus = Flipped(new AXI4Bus)
  })

  val addrWaitValid :: backWaitReady :: Nil = Enum(2)
  val state = RegInit(addrWaitValid)
  when(io.bus.ar.fire) {
    state := backWaitReady
  }.elsewhen(io.bus.r.fire) {
    state := addrWaitValid
  }
  io.bus.aw.ready := false.B
  io.bus.w.ready := false.B
  io.bus.b.valid := false.B
  io.bus.b.bits.resp := 0.U
  io.bus.b.bits.id := 0.U
  io.bus.ar.ready := (state === addrWaitValid)
  io.bus.r.valid := (state === backWaitReady)
  io.bus.r.bits.resp := 0.U
  io.bus.r.bits.last := true.B
  io.bus.r.bits.id := 0.U

  val addrReg = RegEnable(io.bus.ar.bits.addr, io.bus.ar.fire)

  val mtimeReg = RegInit(0.U(64.W))
  mtimeReg := mtimeReg + 1.U

  io.bus.r.bits.data := MuxLookup(addrReg, 0.U)(
    Seq(
      0x02000000.U -> mtimeReg(31, 0),
      0x02000004.U -> mtimeReg(63, 32)
    )
  )

  val devUpdateBox = Module(new DevUpdateBox)
  devUpdateBox.io.clock := clock
  devUpdateBox.io.reset := reset.asBool
  devUpdateBox.io.devType := 2.U
  devUpdateBox.io.devReadWrite := io.bus.r.fire.asUInt << 1
  devUpdateBox.io.devAddr := addrReg
  devUpdateBox.io.devData := io.bus.r.bits.data
}
