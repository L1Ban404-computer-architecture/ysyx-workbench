class ImmGenerator extends Module {
  val io   = IO(
    new Bundle {
      val instruction = Input(UInt(32.W))
      val imm         = Output(UInt(32.W))
    }
  )
  val Iimm = Wire(UInt(32.W))
  val Simm = Wire(UInt(32.W))
  val Bimm = Wire(UInt(32.W))
  val Uimm = Wire(UInt(32.W))
  val Jimm = Wire(UInt(32.W))

  Iimm := Cat(Fill(20, io.instruction(31)), io.instruction(31, 20))
  Simm := Cat(Fill(20, io.instruction(31)), io.instruction(31, 25), io.instruction(11, 7))
  Bimm := Cat(
    Fill(19, io.instruction(31)),
    io.instruction(31),     // imm[12]
    io.instruction(7),      // imm[11]
    io.instruction(30, 25), // imm[10:5]
    io.instruction(11, 8),  // imm[4:1]
    0.U(1.W)                // imm[0]
  )
  Uimm := Cat(io.instruction(31, 12), Fill(12, 0.U))
  Jimm := Cat(
    Fill(11, io.instruction(31)),
    io.instruction(31),     // imm[20]
    io.instruction(19, 12), // imm[19:12]
    io.instruction(20),     // imm[11]
    io.instruction(30, 21), // imm[10:1]
    0.U(1.W)                // imm[0]
  )
}
