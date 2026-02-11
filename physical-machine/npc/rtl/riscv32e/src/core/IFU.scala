package rtl.riscv32e.core

import chisel3._
import chisel3.util._
import rtl.riscv32e.soc.AXI4Bus

class IFU extends Module {
  val io = IO(new Bundle {
    val pcRBus = Flipped(Decoupled(new PCBus))
    val ifBus = Decoupled(new IFBus)
    val instMemBus = new AXI4Bus
  })

  // ===== 状态机 =====
  val sIdle :: sWaitResp :: Nil = Enum(2)
  val state = RegInit(sIdle)
  switch(state) {
    is(sIdle) {
      when(io.instMemBus.ar.fire) { state := Mux(io.instMemBus.r.fire, sIdle, sWaitResp) }
    }
    is(sWaitResp) {
      when(io.instMemBus.r.fire) { state := sIdle }
    }
  }

  // ===== PC 输入 =====
  // 仅在指令成功交付下游时更新 PC
  io.pcRBus.ready := io.ifBus.fire

  // ===== AXI4 读通道 =====
  io.instMemBus.ar.valid := io.pcRBus.valid && (state === sIdle)
  io.instMemBus.ar.bits.addr := io.pcRBus.bits.pc
  io.instMemBus.ar.bits.id := 0.U
  io.instMemBus.ar.bits.len := 0.U
  io.instMemBus.ar.bits.size := 2.U // 4 bytes
  io.instMemBus.ar.bits.burst := 0.U

  // ===== 指令输出直通 ifBus =====
  io.instMemBus.r.ready := io.ifBus.ready
  io.ifBus.valid := io.instMemBus.r.valid
  io.ifBus.bits.pc := io.pcRBus.bits.pc
  io.ifBus.bits.inst := io.instMemBus.r.bits.data
  io.ifBus.bits.resp := io.instMemBus.r.bits.resp

  // ===== AXI4 写通道（未使用）=====
  io.instMemBus.aw.valid := false.B
  io.instMemBus.aw.bits.addr := 0.U
  io.instMemBus.aw.bits.id := 0.U
  io.instMemBus.aw.bits.len := 0.U
  io.instMemBus.aw.bits.size := 0.U
  io.instMemBus.aw.bits.burst := 0.U
  io.instMemBus.w.valid := false.B
  io.instMemBus.w.bits.data := 0.U
  io.instMemBus.w.bits.strb := 0.U
  io.instMemBus.w.bits.last := false.B
  io.instMemBus.b.ready := false.B
}
