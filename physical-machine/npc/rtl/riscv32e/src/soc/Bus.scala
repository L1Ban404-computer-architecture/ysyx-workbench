package rtl.riscv32e.soc

import chisel3._
import chisel3.util._

class AXI4Bus extends Bundle {
  val aw = Decoupled(new AXI4AW)
  val w = Decoupled(new AXI4W)
  val b = Flipped(Decoupled(new AXI4B))
  val ar = Decoupled(new AXI4AR)
  val r = Flipped(Decoupled(new AXI4R))

  // 主设备端初始化（用于未Flipped的AXI4Bus，即Master端口）
  def masterInit(): Unit = {
    aw.valid := false.B
    aw.bits <> DontCare
    w.valid := false.B
    w.bits <> DontCare
    ar.valid := false.B
    ar.bits <> DontCare
    b.ready := false.B
    r.ready := false.B
  }

  // 从设备端初始化（用于Flipped(AXI4Bus)，即Slave端口）
  def slaveInit(): Unit = {
    aw.ready := false.B
    w.ready := false.B
    b.valid := false.B
    b.bits <> DontCare
    ar.ready := false.B
    r.valid := false.B
    r.bits <> DontCare
  }
}

class AXI4AW extends Bundle {
  val addr = UInt(32.W)
  val id = UInt(4.W)
  val len = UInt(8.W)
  val size = UInt(3.W)
  val burst = UInt(2.W)
}

class AXI4W extends Bundle {
  val data = UInt(32.W)
  val strb = UInt(4.W)
  val last = Bool()
}

class AXI4B extends Bundle {
  val resp = UInt(2.W)
  val id = UInt(4.W)
}

class AXI4AR extends Bundle {
  val addr = UInt(32.W)
  val id = UInt(4.W)
  val len = UInt(8.W)
  val size = UInt(3.W)
  val burst = UInt(2.W)
}

class AXI4R extends Bundle {
  val data = UInt(32.W)
  val resp = UInt(2.W)
  val last = Bool()
  val id = UInt(4.W)
}

class AXI4BusExpand extends Bundle {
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

object AXI4BusExpandConnect {
  def apply(left: AXI4Bus, right: AXI4BusExpand) = {
    // AW Channel
    right.awvalid := left.aw.valid
    left.aw.ready := right.awready
    right.awaddr := left.aw.bits.addr
    right.awid := left.aw.bits.id
    right.awlen := left.aw.bits.len
    right.awsize := left.aw.bits.size
    right.awburst := left.aw.bits.burst
    // W Channel
    right.wvalid := left.w.valid
    left.w.ready := right.wready
    right.wdata := left.w.bits.data
    right.wstrb := left.w.bits.strb
    right.wlast := left.w.bits.last
    // B Channel
    left.b.valid := right.bvalid
    right.bready := left.b.ready
    left.b.bits.resp := right.bresp
    left.b.bits.id := right.bid
    // AR Channel
    right.arvalid := left.ar.valid
    left.ar.ready := right.arready
    right.araddr := left.ar.bits.addr
    right.arid := left.ar.bits.id
    right.arlen := left.ar.bits.len
    right.arsize := left.ar.bits.size
    right.arburst := left.ar.bits.burst
    // R Channel
    left.r.valid := right.rvalid
    right.rready := left.r.ready
    left.r.bits.data := right.rdata
    left.r.bits.resp := right.rresp
    left.r.bits.last := right.rlast
    left.r.bits.id := right.rid
  }
}
