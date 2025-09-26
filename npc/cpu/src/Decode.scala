package core

import chisel3._
import chisel3.util._

class ImmGen extends Module {
  import Opcodes._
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
      OP_STORE  -> imms.S, // store
      OP_BRANCH -> imms.B, // branch
      OP_LUI    -> imms.U, // lui
      OP_AUIPC  -> imms.U, // auipc
      OP_JAL    -> imms.J  // jal
    )
  )
}

class AluOpGen extends Module {
  import Opcodes._
  import Funct3._
  import Funct7._
  import AluOp._
  val io = IO(
    new Bundle {
      val funct3 = Input(UInt(3.W))  // funct3 field from instruction
      val funct7 = Input(UInt(7.W))  // funct7 field from instruction
      val opcode = Input(UInt(7.W))  // opcode field from instruction
      val alu_op = Output(UInt(4.W)) // ALU operation code
    }
  )
  io.alu_op := MuxLookup(io.opcode, ALU_ADD)(
    Seq(
      OP_OP     -> MuxLookup(Cat(io.funct7, io.funct3), ALU_ADD)( // R-type
        Seq(
          Cat(F7_SUB, F3_ADD_SUB)  -> ALU_SUB, // SUB
          Cat(F7_ZERO, F3_AND)     -> ALU_AND, // AND
          Cat(F7_ZERO, F3_OR)      -> ALU_OR,  // OR
          Cat(F7_ZERO, F3_XOR)     -> ALU_XOR, // XOR
          Cat(F7_ZERO, F3_SLL)     -> ALU_SLL, // SLL
          Cat(F7_ZERO, F3_SRL_SRA) -> ALU_SRL, // SRL
          Cat(F7_SRA, F3_SRL_SRA)  -> ALU_SRA, // SRA
          Cat(F7_ZERO, F3_SLT)     -> ALU_SLT, // SLT
          Cat(F7_ZERO, F3_SLTU)    -> ALU_SLTU // SLTU
        )
      ),
      OP_OP_IMM -> MuxLookup(io.funct3, ALU_ADD)(
        Seq(
          F3_OR      -> ALU_OR,  // ORI
          F3_XOR     -> ALU_XOR, // XORI
          F3_SLL     -> ALU_SLL, // SLLI
          F3_SRL_SRA -> Mux(     // SRLI or SRAI
            io.funct7 === F7_SRAI,
            ALU_SRA,
            ALU_SRL
          ),
          F3_SLT     -> ALU_SLT, // SLTI
          F3_SLTU    -> ALU_SLTU // SLTIU
        )
      )
    )
  )
}

class FinishBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val instruction = Input(UInt(32.W))
  })
  addResource("FinishBox.v")
}

class Decode extends Module {
  import Opcodes._
  import Funct3._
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
      val mem_wen     = Output(Bool())     // 0: disable, 1: enable
      val reg_wen     = Output(Bool())     // 0: disable, 1: enable
      val reg_sel     = Output(UInt(2.W))  // 0: from ALU, 1: from memory, 2: from pc+4
      val pc_sel      = Output(Bool())     // 0: pc+4, 1: branch target
      val byte_sel    = Output(UInt(2.W))  // 0: byte, 1: helf word, 2:word
      val sign_sel    = Output(Bool())     // 0: load unsigned, 1: load signed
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
      OP_LUI   -> 0.U,   // lui
      OP_AUIPC -> io.pc, // auipc
      OP_JAL   -> io.pc  // jal
    )
  )

  // operand B selection
  io.operand_b := MuxLookup(opcode, io.rsc2)(
    Seq(
      OP_LOAD   -> imm, // load
      OP_OP_IMM -> imm, // immediate arithmetic
      OP_JALR   -> imm, // jalr
      OP_STORE  -> imm, // store
      OP_LUI    -> imm, // lui
      OP_AUIPC  -> imm, // auipc
      OP_JAL    -> imm  // jal
    )
  )

  // alu operation code generation
  val aluOpGen = Module(new AluOpGen)
  aluOpGen.io.funct3 := io.instruction(14, 12)
  aluOpGen.io.funct7 := io.instruction(31, 25)
  aluOpGen.io.opcode := opcode
  io.alu_op          := aluOpGen.io.alu_op

  // control signals
  io.mem_wen := (opcode === OP_STORE)    // store
  io.reg_wen := MuxLookup(opcode, false.B)(
    Seq(
      OP_OP     -> true.B, // R-type
      OP_OP_IMM -> true.B, // I-type arithmetic
      OP_LOAD   -> true.B, // load
      OP_JALR   -> true.B, // jalr
      OP_JAL    -> true.B, // jal
      OP_LUI    -> true.B, // lui
      OP_AUIPC  -> true.B  // auipc
    )
  )
  // 0: from ALU, 1: from memory, 2: from pc+4
  io.reg_sel := MuxLookup(opcode, "b00".U)(
    Seq(
      OP_LOAD -> "b01".U, // load
      OP_JAL  -> "b10".U, // jal
      OP_JALR -> "b10".U  // jalr
    )
  )
  // 0: pc+4, 1: branch target
  io.pc_sel  := (opcode === OP_BRANCH) | // branch
    (opcode === OP_JALR) |  // jalr
    (opcode === OP_AUIPC) | // auipc
    (opcode === OP_JAL)     // jal
  // 0: byte, 1: helf word, 2:word
  io.byte_sel              := MuxLookup(io.instruction(14, 12), "b00".U)(
    Seq(
      F3_LH_SH -> "b01".U, // SH/LH
      F3_LW_SW -> "b10".U  // SW/LW
    )
  )
  io.sign_sel              := MuxLookup(io.instruction(14, 12), true.B)(
    Seq(
      F3_LBU -> false.B, // LBU
      F3_LHU -> false.B  // LHU
    )
  )
  val finishBox = Module(new FinishBox)
  finishBox.io.instruction := io.instruction
}
