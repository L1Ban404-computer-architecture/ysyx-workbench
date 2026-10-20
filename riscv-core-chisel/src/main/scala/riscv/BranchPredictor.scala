package riscv

import chisel3._
import chisel3.util._

class BranchTraining extends Bundle {
  val pc = UInt(32.W)
  val target = UInt(32.W)
  val branch = BranchOp()
  val backward = Bool()
}
class BtbEntry extends Bundle {
  val valid = Bool()
  val pc = UInt(32.W)
  val target = UInt(32.W)
  val taken = Bool()
}
/** Full-PC tags, backward-taken/forward-not-taken; allocation is round robin. */
class BranchPredictor(sets: Int = 1, ways: Int = 4, enabled: Boolean = true) extends Module {
  require(isPow2(sets) && ways > 0)
  val io = IO(new Bundle {
    val pc = Input(UInt(32.W))
    val invalidate = Input(Bool())
    val update = Flipped(Valid(new BranchTraining))
    val taken = Output(Bool())
    val target = Output(UInt(32.W))
  })
  io.taken := false.B
  io.target := 0.U
  if (enabled) {
    val table = RegInit(VecInit(Seq.fill(sets)(VecInit(Seq.fill(ways)(0.U.asTypeOf(new BtbEntry))))))
    val next = RegInit(VecInit(Seq.fill(sets)(0.U(math.max(1, log2Ceil(ways)).W))))
    def index(pc: UInt): UInt = if (sets == 1) 0.U else pc(log2Ceil(sets) + 1, 2)
    val readSet = table(index(io.pc))
    for (way <- 0 until ways) {
      when(readSet(way).valid && readSet(way).pc === io.pc && !io.invalidate) {
        io.taken := readSet(way).taken
        io.target := Mux(readSet(way).taken, readSet(way).target, 0.U)
      }
    }
    val u = io.update.bits
    val set = index(u.pc)
    val hit = VecInit(table(set).map(e => e.valid && e.pc === u.pc))
    val empty = VecInit(table(set).map(e => !e.valid))
    val way = Mux(hit.asUInt.orR, PriorityEncoder(hit),
      Mux(empty.asUInt.orR, PriorityEncoder(empty), next(set)))
    val conditional = Seq(BranchOp.Beq, BranchOp.Bne, BranchOp.Blt, BranchOp.Bge,
      BranchOp.Bltu, BranchOp.Bgeu).map(u.branch === _).reduce(_ || _)
    when(io.invalidate) {
      for (s <- 0 until sets; w <- 0 until ways) table(s)(w).valid := false.B
    }.elsewhen(io.update.valid && (conditional || u.branch === BranchOp.Jal)) {
      table(set)(way).valid := true.B
      table(set)(way).pc := u.pc
      table(set)(way).target := u.target
      table(set)(way).taken := u.branch === BranchOp.Jal || u.backward
      when(!hit.asUInt.orR) { next(set) := Mux(way === (ways - 1).U, 0.U, way + 1.U) }
    }
  }
}
