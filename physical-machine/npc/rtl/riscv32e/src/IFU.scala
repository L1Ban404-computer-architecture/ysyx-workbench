package rtl.riscv32e

import chisel3._
import chisel3.util._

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
  val instMemBox = Module(new InstMemBox)
  // 时钟与复位
  instMemBox.io.clock := this.clock
  instMemBox.io.reset := this.reset.asBool
  // 读地址通道
  instMemBox.io.araddr := Mux(regPcShakeHand, io.regPcBus.bits.pc, pc_reg)
  instMemBox.io.arvalid := (pc_reg_state === PcRegState.PENDING) || regPcShakeHand
  // 读数据通道 (忽略 rresp)
  instMemBox.io.rready := io.ifBus.ready
  io.ifBus.valid := instMemBox.io.rvalid
  io.ifBus.bits.inst := instMemBox.io.rdata
  // 握手信号
  instMemShakeHand := instMemBox.io.arvalid && instMemBox.io.arready
}
