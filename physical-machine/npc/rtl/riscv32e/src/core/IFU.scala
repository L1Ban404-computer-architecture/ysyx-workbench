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

  // ===== 内部握手信号 =====
  val regPcShakeHand = Wire(Bool())
  val instMemShakeHand = Wire(Bool())
  val iduShakeHand = Wire(Bool())

  regPcShakeHand := io.regPcBus.valid && io.regPcBus.ready
  iduShakeHand := io.ifBus.valid && io.ifBus.ready

  // ===== PC 寄存器逻辑 =====
  val pc_reg = RegInit(0.U(32.W))

  when(regPcShakeHand) {
    pc_reg := io.regPcBus.bits.pc
  }
  io.ifBus.bits.pc := pc_reg

  // ===== PC 寄存器状态机逻辑 =====
  val pc_reg_state = RegInit(PcRegState.FREE)

  when(regPcShakeHand) {
    pc_reg_state := PcRegState.PENDING
  }.elsewhen(instMemShakeHand) {
    pc_reg_state := PcRegState.INFLIGHT
  }.elsewhen(iduShakeHand) {
    pc_reg_state := PcRegState.FREE
  }
  io.regPcBus.ready := (pc_reg_state === PcRegState.FREE) || iduShakeHand

  // ===== 指令存储器接口 (AXI4-Lite) =====
  io.instMemBus.ar.valid := (pc_reg_state === PcRegState.PENDING) || regPcShakeHand
  io.instMemBus.ar.addr := Mux(regPcShakeHand, io.regPcBus.bits.pc, pc_reg)
  instMemShakeHand := io.instMemBus.ar.valid && io.instMemBus.ar.ready
  io.instMemBus.r.ready := io.ifBus.ready
  io.ifBus.valid := io.instMemBus.r.valid
  io.ifBus.bits.inst := io.instMemBus.r.data
  io.instMemBus.aw.valid := false.B
  io.instMemBus.aw.addr := 0.U
  io.instMemBus.w.valid := false.B
  io.instMemBus.w.data := 0.U
  io.instMemBus.w.strb := 0.U
  io.instMemBus.b.ready := false.B
}
