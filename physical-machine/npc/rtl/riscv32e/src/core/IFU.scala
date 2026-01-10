package rtl.riscv32e.core

import chisel3._
import chisel3.util._
import rtl.riscv32e.soc.AXI4LiteBus

class IFU extends Module {
  val io = IO(new Bundle {
    val pcRBus = Flipped(Decoupled(new PCBus))
    val ifBus = Decoupled(new IFBus)
    val instMemBus = new AXI4LiteBus
  })

  // ===== 保存 pc 信号 =====
  io.ifBus.bits.pc := RegEnable(io.pcRBus.bits.pc, io.pcRBus.fire)

  // ===== 指令存储器接口 (AXI4-Lite) =====
  // Read Address Channel
  io.instMemBus.ar.valid := io.pcRBus.valid
  io.instMemBus.ar.bits.addr := io.pcRBus.bits.pc
  io.pcRBus.ready := io.instMemBus.ar.ready
  // Read Data Channel
  io.instMemBus.r.ready := io.ifBus.ready
  io.ifBus.valid := io.instMemBus.r.valid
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
}
