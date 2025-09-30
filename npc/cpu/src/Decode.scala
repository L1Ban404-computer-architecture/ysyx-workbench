package core

import chisel3._
import chisel3.util._

class FinishBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val finish = Input(Bool())
    val ret    = Input(UInt(32.W))
  })
  addResource("FinishBox.v")
}

class ImmGen extends Module {
  import Opcodes._
  val io   = IO(
    new Bundle {
      val inst   = Input(UInt(32.W))  // 32-bit inst
      val opcode = Input(UInt(7.W))   // opcode field from inst
      val imm    = Output(UInt(32.W)) // immediate values
    }
  )
  val imms = Wire(new Imms)
  imms.I := Cat(Fill(20, io.inst(31)), io.inst(31, 20))
  imms.S := Cat(Fill(20, io.inst(31)), io.inst(31, 25), io.inst(11, 7))
  imms.B := Cat(
    Fill(19, io.inst(31)),
    io.inst(31),     // imm[12]
    io.inst(7),      // imm[11]
    io.inst(30, 25), // imm[10:5]
    io.inst(11, 8),  // imm[4:1]
    0.U(1.W)         // imm[0]
  )
  imms.U := Cat(io.inst(31, 12), Fill(12, 0.U))
  imms.J := Cat(
    Fill(11, io.inst(31)),
    io.inst(31),     // imm[20]
    io.inst(19, 12), // imm[19:12]
    io.inst(20),     // imm[11]
    io.inst(30, 21), // imm[10:1]
    0.U(1.W)         // imm[0]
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
      val funct3 = Input(UInt(3.W))  // funct3 field from inst
      val funct7 = Input(UInt(7.W))  // funct7 field from inst
      val opcode = Input(UInt(7.W))  // opcode field from inst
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

class RegsFile extends Module {
  val io   = IO(
    new Bundle {
      val rs1   = Input(UInt(5.W))   // source register 1 address
      val rs2   = Input(UInt(5.W))   // source register 2 address
      val rd    = Input(UInt(5.W))   // destination register address
      val wData = Input(UInt(32.W))  // data to write back to register file
      val wen   = Input(Bool())      // write enable
      val rsc1  = Output(UInt(32.W)) // value of source register 1
      val rsc2  = Output(UInt(32.W)) // value of source register 2
      val a0    = Output(UInt(32.W)) // register x10 (a0)
    }
  )
  // Registers initialization
  val regs = RegInit(VecInit(Seq.fill(32)(0.U(32.W))))
  // Registers read
  io.rsc1 := Mux(io.rs1 === 0.U, 0.U, regs(io.rs1))
  io.rsc2 := Mux(io.rs2 === 0.U, 0.U, regs(io.rs2))
  // Registers write
  when(io.wen) {
    regs(io.rd) := io.wData
  }
  io.a0   := regs(10) // a0 is x10
}

class Decode extends Module {
  import Opcodes._
  import Funct3._
  val io       = IO(
    new Bundle {
      val instBus      = Input(new InstBus)     // inst bus from Fetch stage
      val wBackDataBus = Input(new RegBackBus)  // data to write back to register file
      val aluConBus    = Output(new AluConBus)  // ALU control bus to Execute stage
      val memConBus    = Output(new MemConBus)  // Memory control bus to Memory stage
      val wBackConBus  = Output(new RegBackBus) // Write-back control signal
    }
  )
  // inst fetch
  val inst     = io.instBus.inst
  val opcode   = inst(6, 0)
  val funct3   = inst(14, 12)
  val funct7   = inst(31, 25)
  // register read and write
  val regsFile = Module(new RegsFile)
  regsFile.io.rs1   := inst(19, 15)
  regsFile.io.rs2   := inst(24, 20)
  regsFile.io.rd    := inst(11, 7)
  regsFile.io.wData := io.wBackDataBus.wdata
  regsFile.io.wen   := MuxLookup(opcode, false.B)(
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
  io.aluConBus.src1 := regsFile.io.rsc1
  io.aluConBus.src2 := regsFile.io.rsc2
  // immediate generation
  val immGen = Module(new ImmGen)
  immGen.io.inst   := inst
  immGen.io.opcode := opcode
  io.aluConBus.imm := immGen.io.imm
  // alu operation code generation
  val aluOpGen = Module(new AluOpGen)
  aluOpGen.io.funct3       := funct3
  aluOpGen.io.funct7       := funct7
  aluOpGen.io.opcode       := opcode
  io.aluConBus.alu_op      := aluOpGen.io.alu_op
  // ALU operand selection
  io.aluConBus.data2_sel   := MuxLookup(opcode, false.B)(
    Seq(
      OP_OP_IMM -> true.B, // I-type arithmetic
      OP_LOAD   -> true.B, // load
      OP_JALR   -> true.B  // jalr
    )
  )
  // current PC
  io.aluConBus.pc          := io.instBus.pc
  io.aluConBus.jump_branch := MuxLookup(opcode, 0.U(2.W))(
    Seq(
      OP_BRANCH -> 1.U, // branch
      OP_JALR   -> 2.U, // jalr
      OP_JAL    -> 3.U  // jal
    )
  )
  io.aluConBus.auipc       := (opcode === OP_AUIPC) // auipc

  // Memory control signals
  io.memConBus.mem_wen  := (opcode === OP_STORE) // store
  io.memConBus.byte_sel := MuxLookup(inst(14, 12), 0.U)(
    Seq(
      F3_LH_SH -> 1.U, // SH/LH
      F3_LW_SW -> 2.U  // SW/LW
    )
  )
  io.memConBus.sign_sel := MuxLookup(inst(14, 12), true.B)(
    Seq(
      F3_LBU -> false.B, // LBU
      F3_LHU -> false.B  // LHU
    )
  )
  io.memConBus.wdata    := regsFile.io.rsc2

  // Write-back control signals
  io.wBackConBus.reg_sel := MuxLookup(opcode, 0.U)(
    Seq(
      OP_LOAD  -> 1.U, // load
      OP_JAL   -> 2.U, // jal
      OP_JALR  -> 2.U, // jalr
      OP_AUIPC -> 3.U  // auipc
    )
  )
  regsFile.io.wen        := MuxLookup(opcode, false.B)(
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

  // Finish signal handling
  val finBox = Module(new FinishBox)
  finBox.io.finish := (inst === "h00100073".U) // ebreak
  finBox.io.ret    := regsFile.io.a0           // a0 is x10
}
