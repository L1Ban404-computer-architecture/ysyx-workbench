package rtl.riscv32e

import chisel3._
import chisel3.util._

class GprUpdateBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val regs = Input(Vec(32, UInt(32.W)))
  })
  addResource("GprUpdateBox.v")
}

class CsrUpdateBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val regs = Input(Vec(7, UInt(32.W)))
  })
  addResource("CsrUpdateBox.v")
}

class GPRsFile extends Module {
  val io   = IO(
    new Bundle {
      val rs1     = Input(UInt(5.W))   // source register 1 address
      val rs2     = Input(UInt(5.W))   // source register 2 address
      val waddr   = Input(UInt(5.W))   // destination register address
      val wdata   = Input(UInt(32.W))  // data to write back to register file
      val wen     = Input(Bool())      // write enable
      val rs1data = Output(UInt(32.W)) // value of source register 1
      val rs2data = Output(UInt(32.W)) // value of source register 2
      val a0      = Output(UInt(32.W)) // register x10 (a0)
    }
  )
  val regs = RegInit(VecInit(Seq.fill(32)(0.U(32.W))))

  io.rs1data := Mux(io.rs1 === 0.U, 0.U, regs(io.rs1))
  io.rs2data := Mux(io.rs2 === 0.U, 0.U, regs(io.rs2))

  when(io.wen) {
    regs(io.waddr) := io.wdata
  }
  io.a0 := regs(10) // a0 is x10

  val cpuGprUpdate = Module(new GprUpdateBox)
  cpuGprUpdate.io.regs := regs
}

class CSRsFile extends Module {
  /* 先完成后完美，等真正需要更多CSR寄存器时再考虑如何结构化 */
  val io = IO(
    new Bundle {
      val addr  = Input(UInt(12.W))
      val wdata = Input(UInt(32.W))
      val wen   = Input(Bool())
      val rdata = Output(UInt(32.W))
    }
  )

  // CSR 地址定义
  val MCYCLE    = "hb00".U(12.W)
  val MCYCLEH   = "hb80".U(12.W)
  val MCAUSE    = "h342".U(12.W)
  val MTVEC     = "h305".U(12.W)
  val MEPC      = "h341".U(12.W)
  val MVENDORID = "hf11".U(12.W)
  val MARCHID   = "hf12".U(12.W)

  // 寄存器数组（索引 0-6）
  val regs = RegInit(VecInit(Seq.fill(7)(0.U(32.W))))

  // 每周期更新 mcycle
  regs(0) := regs(0) + 1.U
  // mcycleh 在 mcycle 溢出时加 1
  regs(1) := Mux(regs(0) === "hffffffff".U(32.W), regs(1) + 1.U, regs(1))
  regs(2) := Mux(io.wen && (io.addr === MCAUSE), io.wdata, io.wdata) // regs(2))
  regs(3) := Mux(io.wen && (io.addr === MTVEC), io.wdata, io.wdata)  // regs(3))
  regs(4) := Mux(io.wen && (io.addr === MEPC), io.wdata, io.wdata)   // regs(4))
  // 常数寄存器
  regs(5) := "h79737978".U(32.W)                                     // mvendorid: "ysyx"
  regs(6) := "h017eb1a6".U(32.W)                                     // marchid

  // 读出操作
  io.rdata := MuxLookup(io.addr, 0.U(32.W))(
    Seq(
      MCYCLE    -> regs(0),
      MCYCLEH   -> regs(1),
      MCAUSE    -> regs(2),
      MTVEC     -> regs(3),
      MEPC      -> regs(4),
      MVENDORID -> regs(5),
      MARCHID   -> regs(6)
    )
  )

  val cpuCsrUpdate = Module(new CsrUpdateBox)
  cpuCsrUpdate.io.regs := regs
}
