package rtl.riscv32e.core

import chisel3._
import chisel3.util._
import rtl.riscv32e.soc.AXI4LiteBus

object PcRegState extends ChiselEnum {
  // FREE: 可以接受新的PC请求
  // PENDING: 已接受PC请求，等待发送到指令存储器
  // INFLIGHT: 请求已发送，等待指令存储器响应与IDU握手完成
  val FREE, PENDING, INFLIGHT = Value
}

class IFU extends Module {
  val io = IO(new Bundle {
    val regPcBus = Flipped(Decoupled(new PCBus))
    val ifBus = Decoupled(new IFBus)
    val instMemBus = new AXI4LiteBus
  })

  // ===== 旁路无关信号 =====
  io.ifBus.bits.pc := io.regPcBus.bits.pc

  // ===== 指令存储器接口 (AXI4-Lite) =====
  // Read Address Channel
  io.instMemBus.ar.valid := io.regPcBus.valid
  io.instMemBus.ar.addr := io.regPcBus.bits.pc
  io.regPcBus.ready := io.instMemBus.ar.ready
  // Read Data Channel
  io.instMemBus.r.ready := io.ifBus.ready
  io.ifBus.valid := io.instMemBus.r.valid
  io.ifBus.bits.inst := io.instMemBus.r.data
  // Write Address Channel
  io.instMemBus.aw.valid := false.B
  io.instMemBus.aw.addr := 0.U
  // Write Data Channel
  io.instMemBus.w.valid := false.B
  io.instMemBus.w.data := 0.U
  io.instMemBus.w.strb := 0.U
  // Write Response Channel
  io.instMemBus.b.ready := false.B
}
