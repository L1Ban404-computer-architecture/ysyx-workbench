package rtl.riscv32e.core

import chisel3._
import chisel3.util._
import rtl.riscv32e.soc.AXI4Bus

class IFU extends Module {
  val io = IO(new Bundle {
    val pcRBus = Flipped(Decoupled(new PCBus))
    val ifBus = Decoupled(new IFBus)
    val instMemBus = new AXI4Bus
    val excpBus = Decoupled(new ExcpBus)
  })
  io.pcRBus.ready := io.ifBus.fire
  io.ifBus.bits.pc := io.pcRBus.bits.pc

  // ===== IFU 状态机 =====
  val addrWaitReady :: backWaitValid :: exception :: Nil = Enum(3)
  val state = RegInit(addrWaitReady)
  when(io.instMemBus.ar.fire) {
    state := backWaitValid
  }.elsewhen(io.instMemBus.r.fire) {
    state := Mux(io.instMemBus.r.bits.resp =/= 0.U, exception, addrWaitReady)
  }

  // ===== 指令存储器接口 (AXI4-Lite) =====
  // Write Address Channel
  io.instMemBus.aw.valid := false.B
  io.instMemBus.aw.bits.addr := 0.U
  io.instMemBus.aw.bits.id := 0.U
  io.instMemBus.aw.bits.len := 0.U
  io.instMemBus.aw.bits.size := 2.U
  io.instMemBus.aw.bits.burst := 0.U
  // Write Data Channel
  io.instMemBus.w.valid := false.B
  io.instMemBus.w.bits.data := 0.U
  io.instMemBus.w.bits.strb := 0.U
  io.instMemBus.w.bits.last := false.B
  // Write Response Channel
  io.instMemBus.b.ready := false.B
  // Read Address Channel
  io.instMemBus.ar.valid := io.pcRBus.valid && (state === addrWaitReady)
  io.instMemBus.ar.bits.addr := io.pcRBus.bits.pc
  io.instMemBus.ar.bits.id := 0.U
  io.instMemBus.ar.bits.len := 0.U
  io.instMemBus.ar.bits.size := 2.U
  io.instMemBus.ar.bits.burst := 0.U
  // Read Data Channel
  io.instMemBus.r.ready := io.ifBus.ready
  io.ifBus.valid := io.instMemBus.r.valid && (state === backWaitValid)
  io.ifBus.bits.inst := io.instMemBus.r.bits.data

  // ===== 异常处理 =====
  // 出现异常后直接终止，故无需考虑exception到addrWaitReady的状态转移
  io.excpBus.valid := (state === exception)
  io.excpBus.bits.pc := io.pcRBus.bits.pc
  io.excpBus.bits.cause := 1.U // 1: Instruction Access Fault
  io.excpBus.bits.tval := io.pcRBus.bits.pc
}
