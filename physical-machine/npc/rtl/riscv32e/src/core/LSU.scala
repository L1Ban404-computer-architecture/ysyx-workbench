package rtl.riscv32e.core

import chisel3._
import chisel3.util._
import rtl.riscv32e.soc.AXI4Bus

class LSU extends Module {
  val io = IO(
    new Bundle {
      val exBus = Flipped(Decoupled(new EXBus))
      val lsBus = Decoupled(new LSBus)
      val dataMemBus = new AXI4Bus
      val excpBus = Decoupled(new ExcpBus)
    }
  )
  io.lsBus.bits.aluResult := io.exBus.bits.aluResult
  io.lsBus.bits.pc := io.exBus.bits.pc
  io.lsBus.bits.pcOffset := io.exBus.bits.pcOffset
  io.lsBus.bits.rd := io.exBus.bits.rd
  io.lsBus.bits.csrWdata := io.exBus.bits.csrWdata
  io.lsBus.bits.csrAddr := io.exBus.bits.csrAddr
  io.lsBus.bits.conSignals := io.exBus.bits.conSignals

  val memRexcp = Wire(Bool())
  val memWexcp = Wire(Bool())
  val addr = io.exBus.bits.aluResult

  // ===== LSU 状态机 =====
  val addrWaitReady :: dataWaitReady :: backWaitValid :: exception :: Nil = Enum(4)
  val state = RegInit(addrWaitReady)
  when(io.dataMemBus.w.fire) {
    state := backWaitValid
  }.elsewhen(io.dataMemBus.ar.fire || io.dataMemBus.aw.fire) {
    state := Mux(io.dataMemBus.aw.fire, dataWaitReady, backWaitValid)
  }.elsewhen(io.dataMemBus.r.fire || io.dataMemBus.b.fire) {
    state := Mux(memRexcp || memWexcp, exception, addrWaitReady)
  }

  // ===== 写数据准备 =====
  val memWstrb = Wire(UInt(4.W))
  memWstrb := DontCare
  switch(io.exBus.bits.conSignals.byteCon) {
    is(0.U) { memWstrb := 1.U << addr(1, 0) }
    is(1.U) { memWstrb := 3.U << addr(1, 0) }
    is(2.U) { memWstrb := "b1111".U }
  }
  val memWdata = Wire(UInt(32.W))
  val memWdataRaw = io.exBus.bits.rs2data
  memWdata := MuxLookup(addr(1, 0), 0.U)(
    Seq(
      0.U -> memWdataRaw,
      1.U -> (memWdataRaw << 8),
      2.U -> (memWdataRaw << 16),
      3.U -> (memWdataRaw << 24)
    )
  )

  // ===== 存储器接口 (AXI4-Lite) =====
  // 写地址通道
  io.dataMemBus.aw.valid := io.exBus.bits.conSignals.memWen && io.exBus.valid && (state === addrWaitReady)
  io.dataMemBus.aw.bits.addr := addr
  io.dataMemBus.aw.bits.id := 0.U
  io.dataMemBus.aw.bits.len := 0.U
  io.dataMemBus.aw.bits.size := io.exBus.bits.conSignals.byteCon
  io.dataMemBus.aw.bits.burst := 0.U
  // 写数据通道
  io.dataMemBus.w.bits.data := memWdata
  io.dataMemBus.w.bits.strb := memWstrb
  io.dataMemBus.w.bits.last := true.B
  io.dataMemBus.w.valid := io.exBus.bits.conSignals.memWen && io.exBus.valid && (state === addrWaitReady || state === dataWaitReady)
  // 写响应通道
  io.dataMemBus.b.ready := io.lsBus.ready
  memWexcp := io.dataMemBus.b.bits.resp =/= 0.U
  // 读地址通道
  io.dataMemBus.ar.valid := io.exBus.bits.conSignals.memRen && io.exBus.valid && (state === addrWaitReady)
  io.dataMemBus.ar.bits.addr := addr
  io.dataMemBus.ar.bits.id := 0.U
  io.dataMemBus.ar.bits.len := 0.U
  io.dataMemBus.ar.bits.size := io.exBus.bits.conSignals.byteCon
  io.dataMemBus.ar.bits.burst := 0.U
  // 读数据通道
  io.dataMemBus.r.ready := io.lsBus.ready
  val memRdataRaw = io.dataMemBus.r.bits.data
  memRexcp := io.dataMemBus.r.bits.resp =/= 0.U

  val pass = !io.exBus.bits.conSignals.memRen && !io.exBus.bits.conSignals.memWen && io.exBus.valid
  io.lsBus.valid := pass || ((io.dataMemBus.r.valid || io.dataMemBus.b.valid) && (state === backWaitValid))
  io.exBus.ready := io.lsBus.fire

  // ===== 读数据处理 =====
  val memRdata = Wire(UInt(32.W))
  val memRdataShifted = Wire(UInt(32.W))
  val memRdataSign = Wire(Bool())
  memRdataShifted := MuxLookup(addr(1, 0), 0.U)(
    Seq(
      0.U -> memRdataRaw,
      1.U -> (memRdataRaw >> 8),
      2.U -> (memRdataRaw >> 16),
      3.U -> (memRdataRaw >> 24)
    )
  )
  memRdataSign := MuxLookup(addr(1, 0), 0.U)(
    Seq(
      0.U -> Mux(io.exBus.bits.conSignals.byteCon(0), memRdataRaw(15), memRdataRaw(7)),
      1.U -> memRdataRaw(15),
      2.U -> Mux(io.exBus.bits.conSignals.byteCon(0), memRdataRaw(31), memRdataRaw(23)),
      3.U -> memRdataRaw(31)
    )
  )
  memRdata := DontCare
  switch(io.exBus.bits.conSignals.byteCon) {
    is(0.U) {
      memRdata := Cat(
        Fill(24, io.exBus.bits.conSignals.signCon && memRdataSign),
        memRdataShifted(7, 0)
      )
    }
    is(1.U) {
      memRdata := Cat(
        Fill(16, io.exBus.bits.conSignals.signCon && memRdataSign),
        memRdataShifted(15, 0)
      )
    }
    is(2.U) { memRdata := memRdataShifted }
  }
  io.lsBus.bits.memRdata := memRdata

  // ===== 异常处理 =====
  // 出现异常后直接终止，故无需考虑exception到addrWaitReady的状态转移
  io.excpBus.valid := (state === exception)
  io.excpBus.bits.pc := io.exBus.bits.pc
  io.excpBus.bits.cause := Mux(
    io.dataMemBus.r.valid,
    5.U, // Load access fault
    7.U // Store/AMO access fault
  )
  io.excpBus.bits.tval := io.exBus.bits.aluResult

  // 访存信息同步
  val lsUpdateBox = Module(new LSUpdateBox)
  lsUpdateBox.io.readEn := io.dataMemBus.r.fire
  lsUpdateBox.io.writeEn := io.dataMemBus.w.fire
  lsUpdateBox.io.addr := addr
  lsUpdateBox.io.byteCon := io.exBus.bits.conSignals.byteCon
  lsUpdateBox.io.sign := io.exBus.bits.conSignals.signCon
  lsUpdateBox.io.rdata := memRdata
  lsUpdateBox.io.wdata := memWdata
}
