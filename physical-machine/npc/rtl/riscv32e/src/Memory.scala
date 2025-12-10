package rtl.riscv32e

import chisel3._
import chisel3.util._

class Memory extends Module {
  val io                          = IO(
    new Bundle {
      val execute   = Flipped(Decoupled(new ExecuteBus))
      val memoryBus = Decoupled(new MemoryBus)
    }
  )
  val mem_idle :: mem_wait :: Nil = Enum(2)
  val memState                    = RegInit(mem_idle)

  io.execute.ready := true.B

  val in  = io.execute.bits
  val out = io.memoryBus.bits

  out.conSignals := in.conSignals
  out.aluResult  := in.aluResult
  out.pc         := in.pc
  out.pcOffset   := in.pcOffset
  out.rd         := in.rd
  out.csrWdata   := in.csrWdata
  out.csrAddr    := in.csrAddr

  // Calculate byte number from mask: 0001->1, 0011->2, 1111->4
  val byteCon = in.conSignals.byteCon
  val bytenum = Mux(byteCon(3), 4.U(8.W), Mux(byteCon(1), 2.U(8.W), 1.U(8.W)))

  val memBox = Module(new MemBox)
  memBox.io.clock   := this.clock
  memBox.io.reset   := this.reset.asBool
  memBox.io.addr    := in.aluResult
  memBox.io.wen     := in.conSignals.memWen && io.execute.valid
  memBox.io.ren     := in.conSignals.memRen && io.execute.valid
  memBox.io.bytenum := bytenum
  memBox.io.wdata   := in.rs2data

  // Sign/zero extension based on mask and sign control
  val rawRdata      = memBox.io.rdata
  val signCon       = in.conSignals.signCon
  val extendedRdata = MuxCase(
    rawRdata,
    Seq(
      (!byteCon(1)) -> Mux(
        signCon,
        Cat(Fill(24, rawRdata(7)), rawRdata(7, 0)), // sign-extend byte
        Cat(0.U(24.W), rawRdata(7, 0))
      ), // zero-extend byte
      (!byteCon(3)) -> Mux(
        signCon,
        Cat(Fill(16, rawRdata(15)), rawRdata(15, 0)), // sign-extend halfword
        Cat(0.U(16.W), rawRdata(15, 0))
      ) // zero-extend halfword
    )
  )
  out.memRdata := extendedRdata

  val accessFlag = io.execute.valid && (in.conSignals.memWen || in.conSignals.memRen)
  when(accessFlag) {
    memState := mem_wait
  }.elsewhen(memBox.io.reqValid) {
    memState := mem_idle
  }

  io.memoryBus.valid := memBox.io.reqValid || (io.execute.valid && !accessFlag)

  // val memReadBox = Module(new MemReadBox)
  // memReadBox.io.byteCon  := in.conSignals.byteCon
  // memReadBox.io.ren      := in.conSignals.memRen && io.execute.valid
  // memReadBox.io.sign_sel := in.conSignals.signCon
  // memReadBox.io.addr     := in.aluResult
  // out.memRdata           := memReadBox.io.rdata
  // val memWriteBox = Module(new MemWriteBox)
  // memWriteBox.io.clk     := this.clock
  // memWriteBox.io.wen     := in.conSignals.memWen && io.execute.valid
  // memWriteBox.io.byteCon := in.conSignals.byteCon
  // memWriteBox.io.addr    := in.aluResult
  // memWriteBox.io.wdata   := in.rs2data
}
