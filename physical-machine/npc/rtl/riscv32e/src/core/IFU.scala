package rtl.riscv32e.core

import chisel3._
import chisel3.util._
import rtl.riscv32e.soc.AXI4LiteBus

class IFU extends Module {
  val io = IO(new Bundle {
    val pcRBus = Flipped(Decoupled(new PCBus))
    val ifBus = Decoupled(new IFBus)
    val instMemBus = new AXI4LiteBus
    val excpBus = Decoupled(new ExcpBus)
  })
  io.pcRBus.ready := io.ifBus.fire
  io.ifBus.bits.pc := io.pcRBus.bits.pc

  // ===== IFU 状态机 =====
  val addrWaitReady :: backWaitValid :: Nil = Enum(2)
  val state = RegInit(addrWaitReady)
  when(io.instMemBus.ar.fire) {
    state := backWaitValid
  }.elsewhen(io.instMemBus.r.fire) {
    state := addrWaitReady
  }

  // ===== 指令存储器接口 (AXI4-Lite) =====
  // Read Address Channel
  io.instMemBus.ar.valid := io.pcRBus.valid && (state === addrWaitReady)
  io.instMemBus.ar.bits.addr := io.pcRBus.bits.pc
  // Read Data Channel
  io.instMemBus.r.ready := io.ifBus.ready
  io.ifBus.valid := io.instMemBus.r.valid && (state === backWaitValid)
  io.ifBus.bits.inst := io.instMemBus.r.bits.data
  // Write Address Channel
  io.instMemBus.aw.valid := false.B
  io.instMemBus.aw.bits.addr := 0.U
  // Write Data Channel
  io.instMemBus.w.valid := false.B
  io.instMemBus.w.bits.data := 0.U
  io.instMemBus.w.bits.strb := 0.U
  // Write Response Channel
  io.instMemBus.b.ready := false.B

  // ===== 异常处理 =====
  io.excpBus.valid := io.instMemBus.r.valid && (state === backWaitValid) && (io.instMemBus.r.bits.resp =/= 0.U)
  io.excpBus.bits.pc := 0.U
  io.excpBus.bits.cause := 0.U
  io.excpBus.bits.tval := 0.U
}
