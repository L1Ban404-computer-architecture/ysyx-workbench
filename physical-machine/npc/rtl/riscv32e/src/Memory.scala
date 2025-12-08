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
  val memReg = RegInit(VecInit(Seq.fill(256)(0.U(8.W)))) // 1KB memory4
  val addr   = in.aluResult(7, 0)
  // Memory Read
  val rdata  = Wire(UInt(32.W))
  rdata        := 0.U
  when(in.conSignals.memRen) {
    switch(in.conSignals.byteCon) {
      is("b00".U) { // LB / LBU
        val byte = memReg(addr)
        when(in.conSignals.signCon) {
          rdata := Cat(Fill(24, byte(7)), byte)
        }.otherwise {
          rdata := Cat(0.U(24.W), byte)
        }
      }
      is("b01".U) { // LH / LHU
        val half = Cat(memReg(addr + 1.U), memReg(addr))
        when(in.conSignals.signCon) {
          rdata := Cat(Fill(16, half(15)), half)
        }.otherwise {
          rdata := Cat(0.U(16.W), half)
        }
      }
      is("b10".U) { // LW
        rdata := Cat(memReg(addr + 3.U), memReg(addr + 2.U), memReg(addr + 1.U), memReg(addr))
      }
    }
  }
  out.memRdata := rdata
  // Memory Write
  when(in.conSignals.memWen) {
    switch(in.conSignals.byteCon) {
      is("b00".U) { // SB
        memReg(addr) := in.rs2data(7, 0)
      }
      is("b01".U) { // SH
        memReg(addr)       := in.rs2data(7, 0)
        memReg(addr + 1.U) := in.rs2data(15, 8)
      }
      is("b10".U) { // SW
        memReg(addr)       := in.rs2data(7, 0)
        memReg(addr + 1.U) := in.rs2data(15, 8)
        memReg(addr + 2.U) := in.rs2data(23, 16)
        memReg(addr + 3.U) := in.rs2data(31, 24)
      }
    }
  }
}
