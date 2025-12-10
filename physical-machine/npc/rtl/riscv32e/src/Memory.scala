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

  // Pipeline registers to buffer signals from execute stage
  val execute_reg = RegInit(0.U.asTypeOf(new ExecuteBus))
  execute_reg := Mux(io.execute.valid, in, execute_reg)
  val direct_signal = Mux(io.execute.valid, in, execute_reg)
  out.conSignals := direct_signal.conSignals
  out.aluResult  := direct_signal.aluResult
  out.pc         := direct_signal.pc
  out.pcOffset   := direct_signal.pcOffset
  out.rd         := direct_signal.rd
  out.csrWdata   := direct_signal.csrWdata
  out.csrAddr    := direct_signal.csrAddr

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
  val addr_offset   = in.aluResult(1, 0) // address offset in word
  // Extract data based on address offset and mask
  val byte_data     = MuxCase(
    0.U(8.W),
    Seq(
      (addr_offset === 0.U) -> rawRdata(7, 0),
      (addr_offset === 1.U) -> rawRdata(15, 8),
      (addr_offset === 2.U) -> rawRdata(23, 16),
      (addr_offset === 3.U) -> rawRdata(31, 24)
    )
  )
  val halfword_data = Mux(addr_offset(1), rawRdata(31, 16), rawRdata(15, 0))
  // Sign/zero extend based on byteCon
  val extendedRdata = MuxCase(
    rawRdata,
    Seq(
      (!execute_reg.conSignals.byteCon(1)) -> Mux(
        execute_reg.conSignals.signCon,
        Cat(Fill(24, byte_data(7)), byte_data), // sign-extend byte
        Cat(0.U(24.W), byte_data)
      ), // zero-extend byte
      (!execute_reg.conSignals.byteCon(3)) -> Mux(
        execute_reg.conSignals.signCon,
        Cat(Fill(16, halfword_data(15)), halfword_data), // sign-extend halfword
        Cat(0.U(16.W), halfword_data)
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
