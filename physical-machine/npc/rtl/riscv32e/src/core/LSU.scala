package rtl.riscv32e.core

import chisel3._
import chisel3.util._
import rtl.riscv32e.soc.AXI4LiteBus

object ExRegState extends ChiselEnum {
  // FREE: 可以接受新的PC请求
  // PENDING: 已接受PC请求，等待发送到指令存储器
  // INFLIGHT: 请求已发送，等待指令存储器响应与IDU握手完成
  val FREE, PENDING, INFLIGHT = Value
}

class LSU extends Module {
  val io = IO(
    new Bundle {
      val exBus = Flipped(Decoupled(new EXBus))
      val lsBus = Decoupled(new LSBus)
      val dataMemBus = new AXI4LiteBus
    }
  )

  // ===== 内部握手信号 =====
  val exShakeHand = Wire(Bool())
  val memRShakeHand = Wire(Bool())
  val memWShakeHand = Wire(Bool())
  val wbShakeHand = Wire(Bool())
  exShakeHand := io.exBus.valid && io.exBus.ready
  wbShakeHand := io.lsBus.valid && io.lsBus.ready

  // ===== 读写请求队列 =====
  val exReg = RegInit(0.U.asTypeOf(new EXBus))
  when(exShakeHand) {
    exReg := io.exBus.bits
  }
  val req = Mux(exShakeHand, io.exBus.bits, exReg)
  val pass = !req.conSignals.memRen && !req.conSignals.memWen
  // 非访存信号同步
  val synReg = RegEnable(io.exBus.bits, io.exBus.fire)
  io.lsBus.bits.aluResult := synReg.aluResult
  io.lsBus.bits.pc := synReg.pc
  io.lsBus.bits.pcOffset := synReg.pcOffset
  io.lsBus.bits.rd := synReg.rd
  io.lsBus.bits.csrWdata := synReg.csrWdata
  io.lsBus.bits.csrAddr := synReg.csrAddr
  io.lsBus.bits.conSignals := synReg.conSignals

  // ===== 读写请求状态 =====
  val exRegState = RegInit(ExRegState.FREE)

  when(exShakeHand) {
    exRegState := Mux(pass, ExRegState.FREE, ExRegState.PENDING)
  }.elsewhen(memRShakeHand || memWShakeHand) {
    exRegState := ExRegState.INFLIGHT
  }.elsewhen(wbShakeHand) {
    exRegState := ExRegState.FREE
  }
  io.exBus.ready := exRegState === ExRegState.FREE

  // ===== 存储器接口 (AXI4-Lite) =====
  val reqValid = (exRegState === ExRegState.PENDING) || exShakeHand;
  val memRdata = Wire(UInt(32.W))
  val memRvalid = Wire(Bool())
  // 读地址通道
  io.dataMemBus.ar.addr := req.aluResult
  io.dataMemBus.ar.valid := reqValid && req.conSignals.memRen
  memRShakeHand := io.dataMemBus.ar.valid && io.dataMemBus.ar.ready
  // 读数据通道 (忽略 rresp)
  io.dataMemBus.r.ready := io.lsBus.ready
  memRdata := io.dataMemBus.r.data
  memRvalid := io.dataMemBus.r.valid
  // 写地址通道
  io.dataMemBus.aw.addr := req.aluResult
  io.dataMemBus.aw.valid := reqValid && req.conSignals.memWen
  memWShakeHand := io.dataMemBus.aw.valid && io.dataMemBus.aw.ready
  // 写数据通道 (共用写地址握手信号)
  // 应该给每个通道设置独立的状态，后面再改进
  val wvalid = RegInit(false.B)
  when(io.dataMemBus.aw.valid && io.dataMemBus.aw.ready) {
    wvalid := true.B
  }.elsewhen(io.dataMemBus.w.valid && io.dataMemBus.w.ready) {
    wvalid := false.B
  }
  io.dataMemBus.w.data := req.rs2data
  io.dataMemBus.w.strb := req.conSignals.byteCon
  io.dataMemBus.w.valid := wvalid
  // 写响应通道 (忽略 bresp)
  io.dataMemBus.b.ready := true.B
  io.lsBus.valid := MuxCase(
    false.B,
    Seq(
      pass -> exShakeHand,
      req.conSignals.memRen -> io.dataMemBus.r.valid,
      req.conSignals.memWen -> io.dataMemBus.b.valid
    )
  )

  // ===== 读数据处理 =====
  val signCon = req.conSignals.signCon
  val byte_data = memRdata(7, 0)
  val halfword_data = memRdata(15, 0)
  val extendedRdata = MuxCase(
    memRdata,
    Seq(
      (!req.conSignals.byteCon(1)) -> Mux(
        req.conSignals.signCon,
        Cat(Fill(24, byte_data(7)), byte_data), // sign-extend byte
        Cat(0.U(24.W), byte_data) // zero-extend byte
      ),
      (!req.conSignals.byteCon(3)) -> Mux(
        req.conSignals.signCon,
        Cat(Fill(16, halfword_data(15)), halfword_data), // sign-extend halfword
        Cat(0.U(16.W), halfword_data) // zero-extend halfword
      )
    )
  )
  io.lsBus.bits.memRdata := extendedRdata
}
