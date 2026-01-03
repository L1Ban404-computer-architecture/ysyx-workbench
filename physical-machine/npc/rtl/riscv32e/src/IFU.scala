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

  //  Fetch Address Queue(deepth=1)
  val regPcShakeHand = io.regPcBus.valid && io.regPcBus.ready
  val pc_reg = RegInit(0.U(32.W))
  val pc_reg_state = RegInit(PcRegState.FREE)
  val arvalid = (pc_reg_state === PcRegState.PENDING) || regPcShakeHand
  val instMemShakeHand = arvalid && arready
  val iduShakeHand = io.ifBus.valid && io.ifBus.ready
  when(regPcShakeHand) {
    pc_reg_state := PcRegState.PENDING
  }.elsewhen(instMemShakeHand) {
    pc_reg_state := PcRegState.INFLIGHT
  }.elsewhen(iduShakeHand) {
    pc_reg_state := PcRegState.FREE
  }
  io.regPcBus.ready := (pc_reg_state === PcRegState.FREE) || iduShakeHand

  when(regPcShakeHand) {
    pc_reg := io.regPcBus.bits.pc
  }
  val araddr = Mux(regPcShakeHand, io.regPcBus.bits.pc, pc_reg)
  io.ifBus.bits.pc := pc_reg

  // Instantiate instruction memory read box AXI4-Lite
  val instMemBox = Module(new InstMemBox)
  instMemBox.io.clock := this.clock
  instMemBox.io.reset := this.reset.asBool
  // Read address channel(Queue deepth=1, don't need arready)
  instMemBox.io.araddr := araddr
  instMemBox.io.arvalid := arvalid
  val arready = instMemBox.io.arready
  // Read data channel(ignore rresp)
  instMemBox.io.rready := io.ifBus.ready
  io.ifBus.valid := instMemBox.io.rvalid
  io.ifBus.bits.inst := instMemBox.io.rdata
}
