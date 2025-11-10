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
  val MCYCLE    = 0xb00
  val MCYCLEH   = 0xb80
  val MCAUSE    = 0x342
  val MTVEC     = 0x305
  val MEPC      = 0x341
  val MVENDORID = 0xf11
  val MARCHID   = 0xf12

  // 寄存器数组（索引 0-6）
  val regs = RegInit(VecInit(Seq.fill(7)(0.U(32.W))))

  // 为每个寄存器定义默认的下一个值（不考虑写入）
  val nextVals = Seq(
    regs(0) + 1.U,                                                // mcycle: 每周期加1
    Mux(regs(0) === "hffffffff".U(32.W), regs(1) + 1.U, regs(1)), // mcycleh: 溢出加1
    regs(2),                                                      // mcause: 保持
    regs(3),                                                      // mtvec: 保持
    regs(4),                                                      // mepc: 保持
    "h79737978".U(32.W),                                          // mvendorid: "ysyx"
    "h017eb1a6".U(32.W)                                           // marchid
  )

  // 使用 MuxLookup 为每个寄存器生成写入信号
  val writeEnables = Seq(
    io.wen && io.addr === MCYCLE.U,
    io.wen && io.addr === MCYCLEH.U,
    io.wen && io.addr === MCAUSE.U,
    io.wen && io.addr === MTVEC.U,
    io.wen && io.addr === MEPC.U,
    io.wen && io.addr === MVENDORID.U,
    io.wen && io.addr === MARCHID.U
  )

  // 为每个寄存器应用更新逻辑
  for (i <- 0 until 7) {
    regs(i) := Mux(writeEnables(i), io.wdata, nextVals(i))
  }

  // 读出操作：直接用 MuxLookup 而不是动态索引
  io.rdata := MuxLookup(io.addr, 0.U)(
    Seq(
      MCYCLE.U    -> regs(0),
      MCYCLEH.U   -> regs(1),
      MCAUSE.U    -> regs(2),
      MTVEC.U     -> regs(3),
      MEPC.U      -> regs(4),
      MVENDORID.U -> regs(5),
      MARCHID.U   -> regs(6)
    )
  )

  val cpuCsrUpdate = Module(new CsrUpdateBox)
  cpuCsrUpdate.io.regs := regs
}
