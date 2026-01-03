package rtl.riscv32e

import chisel3._
import chisel3.util._

class LSU extends Module {
  val io                          = IO(
    new Bundle {
      val exBus = Flipped(Decoupled(new EXBus))
      val lsBus = Decoupled(new LSBus)
    }
  )
  val mem_idle :: mem_wait :: Nil = Enum(2)
  val memState                    = RegInit(mem_idle)

  io.exBus.ready := true.B

  val in  = io.exBus.bits
  val out = io.lsBus.bits

  // Pipeline registers to buffer signals from execute stage
  val execute_reg = RegInit(0.U.asTypeOf(new EXBus))
  execute_reg := Mux(io.exBus.valid, in, execute_reg)
  val direct_signal = Mux(io.exBus.valid, in, execute_reg)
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
  memBox.io.clock      := this.clock
  memBox.io.reset      := this.reset.asBool
  memBox.io.reqValid   := io.exBus.valid
  memBox.io.reqAddr    := in.aluResult & "hFFFFFFFC".U
  memBox.io.reqWen     := in.conSignals.memWen
  memBox.io.reqRen     := in.conSignals.memRen
  memBox.io.reqBytenum := bytenum
  memBox.io.reqWdata   := in.rs2data
  memBox.io.respReady  := true.B
  // Sign/zero extension based on mask and sign control
  val rawRdata      = memBox.io.respRdata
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

  val accessFlag = io.exBus.valid && (in.conSignals.memWen || in.conSignals.memRen)
  when(accessFlag) {
    memState := mem_wait
  }.elsewhen(memBox.io.respValid) {
    memState := mem_idle
  }

  io.lsBus.valid := memBox.io.respValid || (io.exBus.valid && !accessFlag)
}
