package rtl.riscv32e

import chisel3._
import chisel3.util._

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
  // 非访存信号同步
  io.lsBus.bits.aluResult := exReg.aluResult
  io.lsBus.bits.pc := exReg.pc
  io.lsBus.bits.pcOffset := exReg.pcOffset
  io.lsBus.bits.rd := exReg.rd
  io.lsBus.bits.csrWdata := exReg.csrWdata
  io.lsBus.bits.csrAddr := exReg.csrAddr
  io.lsBus.bits.conSignals := exReg.conSignals
  val req = Mux(exShakeHand, io.exBus.bits, exReg)
  val pass = !req.conSignals.memRen && !req.conSignals.memWen

  // ===== 读写请求状态 =====
  val exRegState = RegInit(ExRegState.FREE)

  when(exShakeHand) {
    exRegState := Mux(pass, ExRegState.INFLIGHT, ExRegState.PENDING)
  }.elsewhen(memRShakeHand || memWShakeHand) {
    exRegState := ExRegState.INFLIGHT
  }.elsewhen(wbShakeHand) {
    exRegState := ExRegState.FREE
  }
  io.exBus.ready := (exRegState === ExRegState.FREE) || wbShakeHand

  // ===== 存储器接口 (AXI4-Lite) =====
  val reqValid = (exRegState === ExRegState.PENDING) || exShakeHand;
  val memRdata = Wire(UInt(32.W))
  val memRvalid = Wire(Bool())
  val memBox = Module(new MemBox)
  // 时钟与复位
  memBox.io.clock := this.clock
  memBox.io.reset := this.reset.asBool
  // 读地址通道
  memBox.io.araddr := req.aluResult
  memBox.io.arvalid := reqValid && req.conSignals.memRen
  memRShakeHand := memBox.io.arvalid && memBox.io.arready
  // 读数据通道 (忽略 rresp)
  memBox.io.rready := io.lsBus.ready
  memRdata := memBox.io.rdata
  memRvalid := memBox.io.rvalid
  // 写地址通道
  memBox.io.awaddr := req.aluResult
  memBox.io.awvalid := reqValid && req.conSignals.memWen
  memWShakeHand := memBox.io.awvalid && memBox.io.awready
  // 写数据通道 (共用写地址握手信号)
  memBox.io.wdata := req.rs2data
  memBox.io.wstrb := req.conSignals.byteCon
  memBox.io.wvalid := memBox.io.awvalid
  // 写响应通道 (忽略 bresp)
  memBox.io.bready := true.B
  io.lsBus.valid := MuxCase(
    false.B,
    Seq(
      pass -> (exRegState === ExRegState.INFLIGHT),
      req.conSignals.memRen -> memBox.io.rvalid,
      req.conSignals.memWen -> memBox.io.bvalid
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
