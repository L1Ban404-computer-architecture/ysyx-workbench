package riscv

import chisel3._
import chisel3.util._

class AxiAddress extends Bundle {
  val addr = UInt(32.W)
  val id = UInt(4.W)
  val len = UInt(8.W)
  val size = UInt(3.W)
  val burst = UInt(2.W)
}

class AxiWrite extends Bundle {
  val data = UInt(32.W)
  val strb = UInt(4.W)
  val last = Bool()
}

class AxiResponse extends Bundle {
  val resp = UInt(2.W)
  val id = UInt(4.W)
}

class AxiRead extends Bundle {
  val resp = UInt(2.W)
  val data = UInt(32.W)
  val last = Bool()
  val id = UInt(4.W)
}

/** AXI4 master view. Instruction and data use IDs zero and one respectively. */
class Axi4Port extends Bundle {
  val aw = Decoupled(new AxiAddress)
  val w = Decoupled(new AxiWrite)
  val b = Flipped(Decoupled(new AxiResponse))
  val ar = Decoupled(new AxiAddress)
  val r = Flipped(Decoupled(new AxiRead))
}

/** One outstanding request, retaining its route through the response handshake. */
class CoreBusRouter(deviceBase: BigInt = 0x02000000L, deviceMask: BigInt = 0xffff0000L)
    extends Module {
  val io = IO(new Bundle {
    val up = Flipped(new CoreBusPort)
    val device = new CoreBusPort
    val fallback = new CoreBusPort
  })
  val busy = RegInit(false.B)
  val ownerDevice = RegInit(false.B)
  val requestDevice = (io.up.req.bits.addr & deviceMask.U(32.W)) ===
    (deviceBase & deviceMask).U(32.W)
  val activeDevice = Mux(busy, ownerDevice, requestDevice)

  io.device.req.bits := io.up.req.bits
  io.fallback.req.bits := io.up.req.bits
  io.device.req.valid := io.up.req.valid && !busy && requestDevice
  io.fallback.req.valid := io.up.req.valid && !busy && !requestDevice
  io.up.req.ready := !busy && Mux(requestDevice, io.device.req.ready, io.fallback.req.ready)
  io.device.rsp.ready := io.up.rsp.ready && activeDevice
  io.fallback.rsp.ready := io.up.rsp.ready && !activeDevice
  io.up.rsp.valid := (busy || io.up.req.valid) &&
    Mux(activeDevice, io.device.rsp.valid, io.fallback.rsp.valid)
  io.up.rsp.bits := Mux(activeDevice, io.device.rsp.bits, io.fallback.rsp.bits)

  when(io.up.rsp.fire) { busy := false.B }
    .elsewhen(io.up.req.fire) { busy := true.B }
  when(io.up.req.fire) { ownerDevice := requestDevice }
}

/** Read-only, cycle-counted mtime; unsupported accesses complete with an error. */
class Clint(mtimeAddress: BigInt = 0x0200bff8L) extends Module {
  val io = IO(new Bundle { val bus = Flipped(new CoreBusPort) })
  val mtime = RegInit(0.U(64.W))
  val responseValid = RegInit(false.B)
  val response = Reg(new CoreResponse)
  mtime := mtime + 1.U

  val low = io.bus.req.bits.addr === mtimeAddress.U(32.W)
  val high = io.bus.req.bits.addr === (mtimeAddress + 4).U(32.W)
  val validRead = !io.bus.req.bits.write && io.bus.req.bits.size === 2.U &&
    io.bus.req.bits.addr(1, 0) === 0.U && (low || high)
  io.bus.req.ready := !responseValid
  io.bus.rsp.valid := responseValid
  io.bus.rsp.bits := response
  when(io.bus.rsp.fire) { responseValid := false.B }
  when(io.bus.req.fire) {
    responseValid := true.B
    response.rdata := Mux(validRead, Mux(low, mtime(31, 0), mtime(63, 32)), 0.U)
    response.error := !validRead
  }
}

/** CoreBus to single-beat AXI, including independently stalled AW and W. */
class MemAxi(axiId: Int = 1) extends Module {
  require(axiId >= 0 && axiId < 16)
  val io = IO(new Bundle {
    val bus = Flipped(new CoreBusPort)
    val axi = new Axi4Port
  })
  val idle :: readResponse :: writeResponse :: Nil = Enum(3)
  val state = RegInit(idle)
  val awSent = RegInit(false.B)
  val wSent = RegInit(false.B)
  val readRequest = state === idle && !awSent && !wSent &&
    io.bus.req.valid && !io.bus.req.bits.write
  val writeRequest = state === idle && io.bus.req.valid && io.bus.req.bits.write
  val writeComplete = writeRequest && (awSent || io.axi.aw.fire) &&
    (wSent || io.axi.w.fire)
  val activeRead = state === readResponse || io.axi.ar.fire
  val activeWrite = state === writeResponse || writeComplete

  val address = Wire(new AxiAddress)
  address.addr := io.bus.req.bits.addr
  address.id := axiId.U
  address.len := 0.U
  address.size := io.bus.req.bits.size
  address.burst := 1.U
  io.axi.aw.valid := writeRequest && !awSent
  io.axi.aw.bits := address
  io.axi.ar.valid := readRequest
  io.axi.ar.bits := address
  io.axi.w.valid := writeRequest && !wSent
  io.axi.w.bits.data := io.bus.req.bits.wdata
  io.axi.w.bits.strb := MuxLookup(io.bus.req.bits.size, 15.U(4.W))(Seq(
    0.U -> (1.U(4.W) << io.bus.req.bits.addr(1, 0))(3, 0),
    1.U -> (3.U(4.W) << io.bus.req.bits.addr(1, 0))(3, 0)))
  io.axi.w.bits.last := true.B
  io.axi.b.ready := activeWrite && io.bus.rsp.ready
  io.axi.r.ready := activeRead && io.bus.rsp.ready
  io.bus.req.ready := state === idle &&
    Mux(io.bus.req.bits.write, writeComplete, io.axi.ar.ready)
  io.bus.rsp.valid := Mux(activeRead, io.axi.r.valid, activeWrite && io.axi.b.valid)
  io.bus.rsp.bits.rdata := Mux(activeRead, io.axi.r.bits.data, 0.U)
  io.bus.rsp.bits.error := Mux(activeRead,
    io.axi.r.bits.resp =/= 0.U || !io.axi.r.bits.last || io.axi.r.bits.id =/= axiId.U,
    activeWrite && (io.axi.b.bits.resp =/= 0.U || io.axi.b.bits.id =/= axiId.U))

  when(state === idle) {
    when(writeRequest) {
      when(io.bus.req.fire) {
        awSent := false.B
        wSent := false.B
        when(!io.bus.rsp.fire) { state := writeResponse }
      }.otherwise {
        when(io.axi.aw.fire) { awSent := true.B }
        when(io.axi.w.fire) { wSent := true.B }
      }
    }.elsewhen(io.bus.req.fire && !io.bus.rsp.fire) { state := readResponse }
  }.elsewhen(io.bus.rsp.fire) { state := idle }
}

/** Data AR has priority; a stalled grant is held, and responses route by ID. */
class AxiArbiter(instructionId: Int = 0, dataId: Int = 1) extends Module {
  require(instructionId != dataId)
  val io = IO(new Bundle {
    val instruction = Flipped(new Axi4Port)
    val data = Flipped(new Axi4Port)
    val out = new Axi4Port
  })
  val locked = RegInit(false.B)
  val ownerData = RegInit(false.B)
  val selectData = Mux(locked, ownerData, io.data.ar.valid)

  io.out.aw <> io.data.aw
  io.out.w <> io.data.w
  io.data.b <> io.out.b
  io.instruction.aw.ready := false.B
  io.instruction.w.ready := false.B
  io.instruction.b.valid := false.B
  io.instruction.b.bits := 0.U.asTypeOf(new AxiResponse)
  io.out.ar.valid := Mux(selectData, io.data.ar.valid, io.instruction.ar.valid)
  io.out.ar.bits := Mux(selectData, io.data.ar.bits, io.instruction.ar.bits)
  io.data.ar.ready := selectData && io.out.ar.ready
  io.instruction.ar.ready := !selectData && io.out.ar.ready

  io.instruction.r.valid := io.out.r.valid && io.out.r.bits.id === instructionId.U
  io.data.r.valid := io.out.r.valid && io.out.r.bits.id === dataId.U
  io.instruction.r.bits := io.out.r.bits
  io.data.r.bits := io.out.r.bits
  io.out.r.ready := io.out.r.valid && MuxLookup(io.out.r.bits.id, false.B)(Seq(
    instructionId.U -> io.instruction.r.ready, dataId.U -> io.data.r.ready))

  when(locked) {
    when(io.out.ar.fire) { locked := false.B }
  }.elsewhen(io.out.ar.valid && !io.out.ar.ready) {
    locked := true.B
    ownerData := selectData
  }
}

/** Optional legacy bridge to slaves that accept only single-beat reads. */
class AxiBurstSplitter extends Module {
  val io = IO(new Bundle {
    val burst = Flipped(new Axi4Port)
    val single = new Axi4Port
  })
  val busy = RegInit(false.B)
  val waiting = RegInit(false.B)
  val base = RegInit(0.U(32.W))
  val id = RegInit(0.U(4.W))
  val length = RegInit(0.U(8.W))
  val size = RegInit(0.U(3.W))
  val beat = RegInit(0.U(8.W))
  val last = beat === length

  io.burst.aw.ready := false.B
  io.burst.w.ready := false.B
  io.burst.b.valid := false.B
  io.burst.b.bits := 0.U.asTypeOf(new AxiResponse)
  io.single.aw.valid := false.B
  io.single.aw.bits := 0.U.asTypeOf(new AxiAddress)
  io.single.w.valid := false.B
  io.single.w.bits := 0.U.asTypeOf(new AxiWrite)
  io.single.b.ready := false.B
  io.burst.ar.ready := !busy && io.single.ar.ready
  io.single.ar.valid := (!busy && io.burst.ar.valid) || (busy && !waiting)
  io.single.ar.bits := io.burst.ar.bits
  io.single.ar.bits.len := 0.U
  io.single.ar.bits.burst := 1.U
  when(busy) {
    io.single.ar.bits.addr := base + (beat << size)
    io.single.ar.bits.id := id
    io.single.ar.bits.size := size
  }
  io.burst.r.valid := waiting && io.single.r.valid
  io.burst.r.bits := io.single.r.bits
  io.burst.r.bits.last := last
  io.burst.r.bits.resp := Mux(io.single.r.bits.resp =/= 0.U || !io.single.r.bits.last,
    2.U, io.single.r.bits.resp)
  io.single.r.ready := waiting && io.burst.r.ready

  when(io.single.ar.fire) {
    when(!busy) {
      base := io.burst.ar.bits.addr
      id := io.burst.ar.bits.id
      length := io.burst.ar.bits.len
      size := io.burst.ar.bits.size
      beat := 0.U
    }
    busy := true.B
    waiting := true.B
  }.elsewhen(io.single.r.fire) {
    waiting := false.B
    when(last) {
      busy := false.B
      beat := 0.U
    }.otherwise { beat := beat + 1.U }
  }
}
