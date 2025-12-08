package rtl.riscv32e

import chisel3._
import chisel3.util._

class Memory extends Module {
  val io = IO(
    new Bundle {
      val execute   = Flipped(Decoupled(new ExecuteBus))
      val memoryBus = Decoupled(new MemoryBus)
    }
  )

  io.execute.ready   := true.B
  io.memoryBus.valid := true.B
  val in  = io.execute.bits
  val out = io.memoryBus.bits

  out.conSignals := in.conSignals
  out.aluResult  := in.aluResult
  out.pc         := in.pc
  out.pcOffset   := in.pcOffset
  out.rd         := in.rd
  out.csrWdata   := in.csrWdata
  out.csrAddr    := in.csrAddr

  val dataMem  = RegInit(VecInit(Seq.fill(256)(0.U(32.W))))
  // Memory Read
  val readData = WireDefault(0.U(32.W))
  when(in.conSignals.memRen) {
    val addr    = in.aluResult(9, 2)
    val rawData = dataMem(addr)
    val offset  = in.aluResult(1, 0)

    readData := MuxCase(
      rawData,
      Seq(
        (in.conSignals.byteCon === "b00".U) -> {
          val byteData = (rawData >> (offset * 8.U))(7, 0)
          Mux(in.conSignals.signCon, Cat(Fill(24, byteData(7)), byteData), Cat(0.U(24.W), byteData))
        },
        (in.conSignals.byteCon === "b01".U) -> {
          val halfData = (rawData >> (offset(1) * 16.U))(15, 0)
          Mux(in.conSignals.signCon, Cat(Fill(16, halfData(15)), halfData), Cat(0.U(16.W), halfData))
        },
        (in.conSignals.byteCon === "b10".U) -> rawData
      )
    )
  }
  out.memRdata := readData
  // Memory Write
  when(in.conSignals.memWen) {
    val addr   = in.aluResult(9, 2)
    val offset = in.aluResult(1, 0)
    when(in.conSignals.byteCon === "b00".U) {
      dataMem(addr) := (dataMem(addr) & ~(0xff.U << (offset * 8.U))) | ((in.rs2data(7, 0)) << (offset * 8.U))
    }.elsewhen(in.conSignals.byteCon === "b01".U) {
      dataMem(addr) := (dataMem(addr) & ~(0xffff.U << (offset(1) * 16.U))) | ((in.rs2data(15, 0)) << (offset(1) * 16.U))
    }.otherwise {
      dataMem(addr) := in.rs2data
    }
  }

  // val memReadBox = Module(new MemReadBox)
  // memReadBox.io.byteCon  := in.conSignals.byteCon
  // memReadBox.io.ren      := in.conSignals.memRen
  // memReadBox.io.sign_sel := in.conSignals.signCon
  // memReadBox.io.addr     := in.aluResult
  // out.memRdata           := memReadBox.io.rdata
  // val memWriteBox = Module(new MemWriteBox)
  // memWriteBox.io.clk     := this.clock
  // memWriteBox.io.wen     := in.conSignals.memWen
  // memWriteBox.io.byteCon := in.conSignals.byteCon
  // memWriteBox.io.addr    := in.aluResult
  // memWriteBox.io.wdata   := in.rs2data
}
