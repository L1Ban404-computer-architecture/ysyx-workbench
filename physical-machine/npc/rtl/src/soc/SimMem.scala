package soc

import chisel3._
import chisel3.experimental.ExtModule
import chisel3.util.HasExtModuleResource
import chisel3.util._

class SimMemBox extends ExtModule with HasExtModuleResource {
  val io = FlatIO(new Bundle {
    val clock = Input(Clock())
    val ren = Input(Bool())
    val wen = Input(Bool())
    val addr = Input(UInt(32.W))
    val wdata = Input(UInt(32.W))
    val wmask = Input(UInt(4.W))
    val rdata = Output(UInt(32.W))
  })
  addResource("/SimMemBox.v")
}

class SimMem extends Module {
  val io = IO(new Bundle {
    val bus = Flipped(new AXI4Bus)
  })

  val box = Module(new SimMemBox)
  box.io.clock := clock

  // States
  val sIdle :: sReadResp :: sWriteData :: sWriteResp :: Nil = Enum(4)
  val state = RegInit(sIdle)

  // Saved request info
  val arAddr = RegInit(0.U(32.W))
  val arId = RegInit(0.U(4.W))
  val awAddr = RegInit(0.U(32.W))
  val awId = RegInit(0.U(4.W))

  // Default box inputs
  box.io.ren := false.B
  box.io.wen := false.B
  box.io.addr := 0.U
  box.io.wdata := 0.U
  box.io.wmask := 0.U

  // Default AXI outputs
  io.bus.ar.ready := false.B
  io.bus.r.valid := false.B
  io.bus.r.bits.data := 0.U
  io.bus.r.bits.resp := 0.U
  io.bus.r.bits.last := true.B
  io.bus.r.bits.id := 0.U

  io.bus.aw.ready := false.B
  io.bus.w.ready := false.B
  io.bus.b.valid := false.B
  io.bus.b.bits.resp := 0.U
  io.bus.b.bits.id := 0.U

  switch(state) {
    is(sIdle) {
      // Accept read or write address
      io.bus.ar.ready := true.B
      io.bus.aw.ready := true.B
      io.bus.w.ready := true.B

      when(io.bus.ar.fire) {
        arAddr := io.bus.ar.bits.addr
        arId := io.bus.ar.bits.id
        state := sReadResp
      }.elsewhen(io.bus.w.fire && io.bus.aw.fire) {
        awAddr := io.bus.aw.bits.addr
        awId := io.bus.aw.bits.id
        box.io.wen := true.B
        box.io.addr := io.bus.aw.bits.addr
        box.io.wdata := io.bus.w.bits.data
        box.io.wmask := io.bus.w.bits.strb
        state := sWriteResp
      }.elsewhen(io.bus.aw.fire) {
        awAddr := io.bus.aw.bits.addr
        awId := io.bus.aw.bits.id
        state := sWriteData
      }
    }

    is(sReadResp) {
      // Do read and respond
      box.io.ren := true.B
      box.io.addr := arAddr

      io.bus.r.valid := true.B
      io.bus.r.bits.data := box.io.rdata
      io.bus.r.bits.last := true.B
      io.bus.r.bits.id := arId
      io.bus.r.bits.resp := 0.U

      when(io.bus.r.fire) {
        state := sIdle
      }
    }

    is(sWriteData) {
      // Accept write data
      io.bus.w.ready := true.B

      when(io.bus.w.fire) {
        box.io.wen := true.B
        box.io.addr := awAddr
        box.io.wdata := io.bus.w.bits.data
        box.io.wmask := io.bus.w.bits.strb
        state := sWriteResp
      }
    }

    is(sWriteResp) {
      // Write response
      io.bus.b.valid := true.B
      io.bus.b.bits.resp := 0.U
      io.bus.b.bits.id := awId

      when(io.bus.b.fire) {
        state := sIdle
      }
    }
  }
}
