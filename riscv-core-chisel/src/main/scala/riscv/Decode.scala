// SPDX-License-Identifier: Apache-2.0
package riscv

import chisel3._
import chisel3.util._

object AluOp extends ChiselEnum {
  val Add, Sub, Sll, Slt, Sltu, Xor, Srl, Sra, Or, And, PassB = Value
}
object BranchOp extends ChiselEnum {
  val None, Jal, Jalr, Beq, Bne, Blt, Bge, Bltu, Bgeu = Value
}
object MemCmd extends ChiselEnum { val None, Load, Store = Value }
object WbSel extends ChiselEnum { val None, Alu, Mem, Pc4, Csr = Value }
object CsrCmd extends ChiselEnum { val None, Rw, Rs, Rc = Value }
object SystemOp extends ChiselEnum { val None, Ecall, Ebreak, Mret = Value }
object CsrIndex extends ChiselEnum {
  val Invalid, Mstatus, Mtvec, Mepc, Mcause, Mtval, Mvendorid, Marchid = Value

  def fromAddress(address: UInt): Type = MuxLookup(address, Invalid)(Seq(
    "h300".U -> Mstatus, "h305".U -> Mtvec, "h341".U -> Mepc,
    "h342".U -> Mcause, "h343".U -> Mtval,
    "hf11".U -> Mvendorid, "hf12".U -> Marchid
  ))
}

/** Normalized instruction semantics, shared by decode and the pipeline. */
class Decoded extends Bundle {
  val rs1 = UInt(5.W)
  val rs2 = UInt(5.W)
  val rd = UInt(5.W)
  val rs1Used = Bool()
  val rs2Used = Bool()
  val aluOp = AluOp()
  val opAPc = Bool()
  val opBImm = Bool()
  val branchOp = BranchOp()
  val memCmd = MemCmd()
  val memSize = UInt(2.W)
  val memSignExt = Bool()
  val wbSel = WbSel()
  val csrCmd = CsrCmd()
  val csrIndex = CsrIndex()
  val csrWrite = Bool()
  val csrUseImm = Bool()
  val systemOp = SystemOp()
  val fenceI = Bool()
  val illegal = Bool()
  val imm = UInt(32.W)
}

/** RV32I/E, Zicsr and Zifencei decoder. Reserved FENCE fields are ignored. */
class Decode(rve: Boolean = true) extends Module {
  val io = IO(new Bundle {
    val instr = Input(UInt(32.W))
    val decoded = Output(new Decoded)
  })

  val instr = io.instr
  val opcode = instr(6, 0)
  val funct3 = instr(14, 12)
  val funct7 = instr(31, 25)
  val d = WireDefault(0.U.asTypeOf(new Decoded))
  d.rs1 := instr(19, 15)
  d.rs2 := instr(24, 20)
  d.rd := instr(11, 7)
  d.memSize := 2.U
  d.illegal := true.B

  val immI = instr(31, 20).asSInt.pad(32).asUInt
  val immS = Cat(instr(31, 25), instr(11, 7)).asSInt.pad(32).asUInt
  val immB = Cat(instr(31), instr(7), instr(30, 25), instr(11, 8), 0.U(1.W)).asSInt.pad(32).asUInt
  val immU = Cat(instr(31, 12), 0.U(12.W))
  val immJ = Cat(instr(31), instr(19, 12), instr(20), instr(30, 21), 0.U(1.W)).asSInt.pad(32).asUInt

  val arithmetic = MuxLookup(funct3, AluOp.Add)(Seq(
    0.U -> AluOp.Add, 1.U -> AluOp.Sll, 2.U -> AluOp.Slt, 3.U -> AluOp.Sltu,
    4.U -> AluOp.Xor, 5.U -> AluOp.Srl, 6.U -> AluOp.Or, 7.U -> AluOp.And
  ))
  val branch = MuxLookup(funct3, BranchOp.None)(Seq(
    0.U -> BranchOp.Beq, 1.U -> BranchOp.Bne, 4.U -> BranchOp.Blt,
    5.U -> BranchOp.Bge, 6.U -> BranchOp.Bltu, 7.U -> BranchOp.Bgeu
  ))

  switch(opcode) {
    is("b0110111".U) { // LUI
      d.imm := immU
      d.aluOp := AluOp.PassB
      d.opBImm := true.B
      d.wbSel := WbSel.Alu
      d.illegal := false.B
    }
    is("b0010111".U) { // AUIPC
      d.imm := immU
      d.opAPc := true.B
      d.opBImm := true.B
      d.wbSel := WbSel.Alu
      d.illegal := false.B
    }
    is("b1101111".U) { // JAL
      d.imm := immJ
      d.opAPc := true.B
      d.opBImm := true.B
      d.branchOp := BranchOp.Jal
      d.wbSel := WbSel.Pc4
      d.illegal := false.B
    }
    is("b1100111".U) { // JALR
      when(funct3 === 0.U) {
        d.imm := immI
        d.opBImm := true.B
        d.branchOp := BranchOp.Jalr
        d.wbSel := WbSel.Pc4
        d.illegal := false.B
      }
    }
    is("b1100011".U) { // Conditional branches
      d.imm := immB
      d.opAPc := true.B
      d.opBImm := true.B
      d.branchOp := branch
      d.illegal := branch === BranchOp.None
    }
    is("b0000011".U) { // Loads
      val legal = funct3 === 0.U || funct3 === 1.U || funct3 === 2.U ||
        funct3 === 4.U || funct3 === 5.U
      d.imm := immI
      d.opBImm := true.B
      d.memCmd := Mux(legal, MemCmd.Load, MemCmd.None)
      d.wbSel := Mux(legal, WbSel.Mem, WbSel.None)
      d.memSize := MuxLookup(funct3, 2.U)(Seq(0.U -> 0.U, 4.U -> 0.U, 1.U -> 1.U, 5.U -> 1.U))
      d.memSignExt := legal && !funct3(2)
      d.illegal := !legal
    }
    is("b0100011".U) { // Stores
      d.imm := immS
      d.opBImm := true.B
      d.memCmd := Mux(funct3 <= 2.U, MemCmd.Store, MemCmd.None)
      d.memSize := MuxLookup(funct3, 2.U)(Seq(0.U -> 0.U, 1.U -> 1.U))
      d.illegal := funct3 > 2.U
    }
    is("b0010011".U) { // Integer immediate operations
      val shiftLegal = Mux(funct3 === 1.U, funct7 === 0.U,
        Mux(funct3 === 5.U, funct7 === 0.U || funct7 === "h20".U, true.B))
      d.imm := immI
      d.opBImm := true.B
      d.aluOp := Mux(funct3 === 5.U,
        Mux(funct7 === "h20".U, AluOp.Sra, Mux(funct7 === 0.U, AluOp.Srl, AluOp.Add)), arithmetic)
      d.wbSel := Mux(shiftLegal, WbSel.Alu, WbSel.None)
      d.illegal := !shiftLegal
    }
    is("b0110011".U) { // Integer register operations
      val alternate = funct7 === "h20".U && (funct3 === 0.U || funct3 === 5.U)
      val legal = funct7 === 0.U || alternate
      d.aluOp := Mux(alternate, Mux(funct3 === 0.U, AluOp.Sub, AluOp.Sra),
        Mux(funct7 === 0.U, arithmetic, AluOp.Add))
      d.wbSel := Mux(legal, WbSel.Alu, WbSel.None)
      d.illegal := !legal
    }
    is("b0001111".U) { // FENCE / FENCE.I
      d.illegal := funct3 > 1.U
      d.fenceI := funct3 === 1.U
    }
    is("b1110011".U) {
      when(funct3 === 0.U) {
        switch(instr) {
          is("h00000073".U) { d.systemOp := SystemOp.Ecall; d.illegal := false.B }
          is("h00100073".U) { d.systemOp := SystemOp.Ebreak; d.illegal := false.B }
          is("h30200073".U) { d.systemOp := SystemOp.Mret; d.illegal := false.B }
        }
      }.otherwise {
        val command = MuxLookup(funct3(1, 0), CsrCmd.None)(Seq(
          1.U -> CsrCmd.Rw, 2.U -> CsrCmd.Rs, 3.U -> CsrCmd.Rc
        ))
        val index = CsrIndex.fromAddress(instr(31, 20))
        // RS/RC write intent depends on the register number or zimm, never its value.
        val write = command === CsrCmd.Rw || instr(19, 15).orR
        val legal = command =/= CsrCmd.None && index =/= CsrIndex.Invalid &&
          !(write && instr(31, 30).andR)
        d.csrUseImm := funct3(2)
        d.imm := Mux(funct3(2), instr(19, 15), 0.U)
        d.illegal := !legal
        when(legal) {
          d.csrCmd := command
          d.csrIndex := index
          d.csrWrite := write
          d.wbSel := WbSel.Csr
        }
      }
    }
  }

  d.rs1Used := Seq(0x67, 0x63, 0x03, 0x23, 0x13, 0x33).map(n => opcode === n.U).reduce(_ || _) ||
    (opcode === "h73".U && d.csrCmd =/= CsrCmd.None && !d.csrUseImm)
  d.rs2Used := Seq(0x63, 0x23, 0x33).map(n => opcode === n.U).reduce(_ || _)

  io.decoded := d
  if (rve) {
    when((d.wbSel =/= WbSel.None && d.rd(4)) || (d.rs1Used && d.rs1(4)) || (d.rs2Used && d.rs2(4))) {
      io.decoded.illegal := true.B
    }
  }
}

/** Combinational datapath helpers; no module boundaries or duplicated instruction decoding. */
object Datapath {
  def alu(op: AluOp.Type, a: UInt, b: UInt): UInt = MuxLookup(op, 0.U(32.W))(Seq(
    AluOp.Add -> (a + b), AluOp.Sub -> (a - b), AluOp.Sll -> (a << b(4, 0))(31, 0),
    AluOp.Slt -> (a.asSInt < b.asSInt).asUInt, AluOp.Sltu -> (a < b).asUInt,
    AluOp.Xor -> (a ^ b), AluOp.Srl -> (a >> b(4, 0)),
    AluOp.Sra -> (a.asSInt >> b(4, 0)).asUInt, AluOp.Or -> (a | b),
    AluOp.And -> (a & b), AluOp.PassB -> b
  ))

  def branchTaken(op: BranchOp.Type, a: UInt, b: UInt): Bool = MuxLookup(op, false.B)(Seq(
    BranchOp.Jal -> true.B, BranchOp.Jalr -> true.B,
    BranchOp.Beq -> (a === b), BranchOp.Bne -> (a =/= b),
    BranchOp.Blt -> (a.asSInt < b.asSInt), BranchOp.Bge -> (a.asSInt >= b.asSInt),
    BranchOp.Bltu -> (a < b), BranchOp.Bgeu -> (a >= b)
  ))

  def branchTarget(op: BranchOp.Type, aluTarget: UInt): UInt =
    Mux(op === BranchOp.Jalr, Cat(aluTarget(31, 1), 0.U(1.W)), aluTarget)
}
