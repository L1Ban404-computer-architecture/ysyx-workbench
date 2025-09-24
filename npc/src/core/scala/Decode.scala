package core

import chisel3._
import chisel3.util._

class Imms extends Bundle {
  val I = UInt(32.W)
  val S = UInt(32.W)
  val B = UInt(32.W)
  val U = UInt(32.W)
  val J = UInt(32.W)
}

class ImmGen extends Module {
  val io   = IO(
    new Bundle {
      val instruction = Input(UInt(32.W))  // 32-bit instruction
      val opcode      = Input(UInt(7.W))   // opcode field from instruction
      val imm         = Output(UInt(32.W)) // immediate values
    }
  )
  val imms = Wire(new Imms)
  imms.I := Cat(Fill(20, io.instruction(31)), io.instruction(31, 20))
  imms.S := Cat(Fill(20, io.instruction(31)), io.instruction(31, 25), io.instruction(11, 7))
  imms.B := Cat(
    Fill(19, io.instruction(31)),
    io.instruction(31),     // imm[12]
    io.instruction(7),      // imm[11]
    io.instruction(30, 25), // imm[10:5]
    io.instruction(11, 8),  // imm[4:1]
    0.U(1.W)                // imm[0]
  )
  imms.U := Cat(io.instruction(31, 12), Fill(12, 0.U))
  imms.J := Cat(
    Fill(11, io.instruction(31)),
    io.instruction(31),     // imm[20]
    io.instruction(19, 12), // imm[19:12]
    io.instruction(20),     // imm[11]
    io.instruction(30, 21), // imm[10:1]
    0.U(1.W)                // imm[0]
  )

  io.imm := MuxLookup(io.opcode, imms.I)(
    Seq(
      "b0100011".U -> imms.S, // store
      "b1100011".U -> imms.B, // branch
      "b0110111".U -> imms.U, // lui
      "b0010111".U -> imms.U, // auipc
      "b1101111".U -> imms.J  // jal
    )
  )
}

class AluOpGen extends Module {
  val io   = IO(
    new Bundle {
      val funct3 = Input(UInt(3.W))  // funct3 field from instruction
      val funct7 = Input(UInt(7.W))  // funct7 field from instruction
      val opcode = Input(UInt(7.W))  // opcode field from instruction
      val alu_op = Output(UInt(4.W)) // ALU operation code
    }
  )
  val ADD  = "b0000".U
  val SUB  = "b0001".U
  val AND  = "b0010".U
  val OR   = "b0011".U
  val XOR  = "b0100".U
  val SLL  = "b0101".U
  val SRL  = "b0110".U
  val SRA  = "b0111".U
  val SLT  = "b1000".U
  val SLTU = "b1001".U
  io.alu_op := MuxLookup(io.opcode, ADD)(
    Seq(
      "b0110011".U -> MuxLookup(Cat(io.funct7, io.funct3), ADD)( // R-type
        Seq(
          Cat("b0000000".U, "b000".U) -> ADD, // ADD
          Cat("b0100000".U, "b000".U) -> SUB, // SUB
          Cat("b0000000".U, "b111".U) -> AND, // AND
          Cat("b0000000".U, "b110".U) -> OR,  // OR
          Cat("b0000000".U, "b100".U) -> XOR, // XOR
          Cat("b0000000".U, "b001".U) -> SLL, // SLL
          Cat("b0000000".U, "b101".U) -> SRL, // SRL
          Cat("b0100000".U, "b101".U) -> SRA, // SRA
          Cat("b0000000".U, "b010".U) -> SLT, // SLT
          Cat("b0000000".U, "b011".U) -> SLTU // SLTU
        )
      ),
      "b0010011".U -> MuxLookup(io.funct3, ADD)(                 // I-type arithmetic
        Seq(
          "b000".U -> ADD, // ADDI
          "b111".U -> AND, // ANDI
          "b110".U -> OR,  // ORI
          "b100".U -> XOR, // XORI
          "b001".U -> SLL, // SLLI
          "b101".U -> Mux( // SRLI or SRAI
            io.funct7 === "b0100000".U,
            SRA,
            SRL
          ),
          "b010".U -> SLT, // SLTI
          "b011".U -> SLTU // SLTIU
        )
      ),
      "b0000011".U -> ADD,                                       // load (e.g., LW)
      "b0100011".U -> ADD,                                       // store (e.g., SW)
      "b1100111".U -> ADD,                                       // jalr
      "b1101111".U -> ADD                                        // jal
    )
  )
}

class Decode extends Module {
  val io     = IO(
    new Bundle {
      val pc          = Input(UInt(32.W))  // pc
      val instruction = Input(UInt(32.W))  // instruction
      val rs1         = Output(UInt(5.W))  // source register 1
      val rs2         = Output(UInt(5.W))  // source register 2
      val rd          = Output(UInt(5.W))  // destination register
      val rsc1        = Input(UInt(32.W))  // value of source register 1
      val rsc2        = Input(UInt(32.W))  // value of source register 2
      val operand_a   = Output(UInt(32.W)) // operand A for ALU
      val operand_b   = Output(UInt(32.W)) // operand B for ALU
      val alu_op      = Output(UInt(4.W))  // ALU operation
      val mem_wen     = Output(Bool())     // write enable for memory
      val reg_wen     = Output(Bool())     // write enable for register file
      val reg_sel     = Output(Bool())     // reg selection for load
      val pc_sel      = Output(Bool())     // pc selection for branch/jump
      val byte_sel    = Output(UInt(2.W))  // byte selection for store
      val halt        = Output(Bool())     // halt signal
    }
  )
  // opcode extraction
  val opcode = io.instruction(6, 0)

  // register read and write address
  io.rs1 := io.instruction(19, 15)
  io.rs2 := io.instruction(24, 20)
  io.rd  := io.instruction(11, 7)

  // immediate generation
  val imm    = Wire(UInt(32.W))
  val immGen = Module(new ImmGen)
  immGen.io.instruction := io.instruction
  immGen.io.opcode      := io.instruction(6, 0)
  imm                   := immGen.io.imm

  // operand A selection
  io.operand_a := MuxLookup(opcode, io.rsc1)(
    Seq(
      "b0110111".U -> 0.U,  // lui
      "b0010111".U -> io.pc // auipc
    )
  )

  // operand B selection
  io.operand_b := MuxLookup(opcode, io.rsc2)(
    Seq(
      "b0000011".U -> imm, // load
      "b0010011".U -> imm, // immediate arithmetic
      "b1100111".U -> imm, // jalr
      "b0100011".U -> imm, // store
      "b0110111".U -> imm, // lui
      "b0010111".U -> imm, // auipc
      "b1101111".U -> imm  // jal
    )
  )

  // alu operation code generation
  val aluOpGen = Module(new AluOpGen)
  aluOpGen.io.funct3 := io.instruction(14, 12)
  aluOpGen.io.funct7 := io.instruction(31, 25)
  aluOpGen.io.opcode := opcode
  io.alu_op          := aluOpGen.io.alu_op

  // control signals
  io.mem_wen  := (opcode === "b0100011".U)          // store
  io.reg_wen  := MuxLookup(opcode, false.B)(
    Seq(
      "b0110011".U -> true.B, // R-type
      "b0010011".U -> true.B, // I-type arithmetic
      "b0000011".U -> true.B, // load
      "b1100111".U -> true.B, // jalr
      "b1101111".U -> true.B, // jal
      "b0110111".U -> true.B, // lui
      "b0010111".U -> true.B  // auipc
    )
  )
  io.reg_sel  := (opcode === "b0000011".U)          // load
  io.pc_sel   := (opcode === "b1100011".U)          // branch/jump
  io.byte_sel := MuxLookup(io.instruction(14, 12), "b00".U)(
    Seq(
      "b000".U -> "b00".U, // SB
      "b001".U -> "b01".U, // SH
      "b010".U -> "b10".U  // SW
    )
  )
  io.halt     := (io.instruction === "h0000006f".U) // jal to self
}
