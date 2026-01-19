package rtl.riscv32e.soc

import chisel3._
import chisel3.util._
import rtl.riscv32e.core.Core

class AXI4Bus extends Bundle {
  val awready = Input(Bool())
  val awvalid = Output(Bool())
  val awaddr = Output(UInt(32.W))
  val awid = Output(UInt(4.W))
  val awlen = Output(UInt(8.W))
  val awsize = Output(UInt(3.W))
  val awburst = Output(UInt(2.W))
  val wready = Input(Bool())
  val wvalid = Output(Bool())
  val wdata = Output(UInt(32.W))
  val wstrb = Output(UInt(4.W))
  val wlast = Output(Bool())
  val bready = Output(Bool())
  val bvalid = Input(Bool())
  val bresp = Input(UInt(2.W))
  val bid = Input(UInt(4.W))
  val arready = Input(Bool())
  val arvalid = Output(Bool())
  val araddr = Output(UInt(32.W))
  val arid = Output(UInt(4.W))
  val arlen = Output(UInt(8.W))
  val arsize = Output(UInt(3.W))
  val arburst = Output(UInt(2.W))
  val rready = Output(Bool())
  val rvalid = Input(Bool())
  val rresp = Input(UInt(2.W))
  val rdata = Input(UInt(32.W))
  val rlast = Input(Bool())
  val rid = Input(UInt(4.W))
}

class ysyx_25080230 extends Module {
  val io = IO(new Bundle {
    val interrupt = Input(Bool())
    val master = new AXI4Bus
    val slave = Flipped(new AXI4Bus)
  })

  val clint = Module(new CLINT)
  val core = Module(new Core)
  val bus = Wire(new AXI4LiteBus)
  bus.aw.ready := io.master.awready
  io.master.awvalid := bus.aw.valid
  io.master.awaddr := bus.aw.bits.addr
  io.master.awid := 0.U
  io.master.awlen := 0.U
  io.master.awsize := 2.U
  io.master.awburst := 0.U
  bus.w.ready := io.master.wready
  io.master.wvalid := bus.w.valid
  io.master.wdata := bus.w.bits.data
  io.master.wstrb := bus.w.bits.strb
  io.master.wlast := true.B
  io.master.bready := bus.b.ready
  bus.b.valid := io.master.bvalid
  bus.b.bits.resp := io.master.bresp
  bus.ar.ready := io.master.arready
  io.master.arvalid := bus.ar.valid
  io.master.araddr := bus.ar.bits.addr
  io.master.arid := 0.U
  io.master.arlen := 0.U
  io.master.arsize := 2.U
  io.master.arburst := 0.U
  io.master.rready := bus.r.ready
  bus.r.valid := io.master.rvalid
  bus.r.bits.data := io.master.rdata
  bus.r.bits.resp := io.master.rresp

  val busArbiter = Module(
    new BusArbiter(
      masterCount = 2,
      slaveCount = 2,
      slaveArea = Seq(
        Seq((0x0f000000L, 0xffffffffL)),
        Seq((0x02000000L, 0x0200ffffL))
      )
    )
  )
  busArbiter.io.masters(0) <> core.io.instMemBus
  busArbiter.io.masters(1) <> core.io.dataMemBus
  busArbiter.io.slaves(0) <> bus
  busArbiter.io.slaves(1) <> clint.io.bus

  // Set all slave outputs to 0
  io.slave.getElements.foreach { elem =>
    if (reflect.DataMirror.directionOf(elem) == ActualDirection.Output) {
      elem := 0.U
    }
  }

}
