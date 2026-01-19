package rtl.riscv32e.soc

import chisel3._
import chisel3.util._

class AXI4LiteBus extends Bundle {
  // Read Address Channel
  val ar = Decoupled(new Bundle {
    val addr = Output(UInt(32.W))
  })
  // Read Data Channel
  val r = Flipped(Decoupled(new Bundle {
    val data = Output(UInt(32.W))
    val resp = Output(UInt(2.W))
  }))
  // Write Address Channel
  val aw = Decoupled(new Bundle {
    val addr = Output(UInt(32.W))
  })
  // Write Data Channel
  val w = Decoupled(new Bundle {
    val data = Output(UInt(32.W))
    val strb = Output(UInt(4.W))
  })
  // Write Response Channel
  val b = Flipped(Decoupled(new Bundle {
    val resp = Output(UInt(2.W))
  }))
}

class BusArbiter(val masterCount: Int, val slaveCount: Int, val slaveArea: Seq[Seq[(Long, Long)]]) extends Module {
  val io = IO(new Bundle {
    val masters = Vec(masterCount, Flipped(new AXI4LiteBus))
    val slaves = Vec(slaveCount, new AXI4LiteBus)
  })
  require(slaveArea.length == slaveCount, s"slaveArea length (${slaveArea.length}) must equal slaveCount ($slaveCount)")

  // master-slave 连接矩阵
  val msMatrix = Vec(masterCount, Vec(slaveCount, Bool()));
  val rReqMat = Wire(msMatrix)
  val rConMat = Wire(msMatrix)
  val rConMatReg = RegInit(0.U.asTypeOf(msMatrix))
  val wReqMat = Wire(msMatrix)
  val wConMat = Wire(msMatrix)
  val wConMatReg = RegInit(0.U.asTypeOf(msMatrix))

  // 读请求矩阵
  for (i <- 0 until masterCount) {
    for (j <- 0 until slaveCount) {
      val addrRange = slaveArea(j)
      val addr = io.masters(i).ar.bits.addr
      val inRange = addrRange.map { case (start, end) => addr >= start.U && addr < end.U }.reduce(_ || _)
      if (i == 0) {
        rReqMat(i)(j) := inRange && io.masters(i).ar.valid
      } else {
        // 检查是否有更高优先级的 master 已经请求了同一个 slave
        val higherPriorityReq = (0 until i).map(k => rReqMat(k)(j)).reduce(_ || _)
        rReqMat(i)(j) := inRange && io.masters(i).ar.valid && !higherPriorityReq
      }
    }
  }
  // 更新读连接寄存器
  for (i <- 0 until masterCount) {
    for (j <- 0 until slaveCount) {
      val shakeHand = rConMat(i)(j) && io.masters(i).r.valid && io.slaves(j).r.ready
      rConMatReg(i)(j) := Mux(shakeHand, false.B, rConMat(i)(j))
    }
  }
  // 读连接仲裁，slave 优先选择已连接的 master
  for (j <- 0 until slaveCount) {
    val slaveConnected = rConMatReg.map(_(j)).reduce(_ || _)
    for (i <- 0 until masterCount) {
      rConMat(i)(j) := Mux(slaveConnected, rConMatReg(i)(j), rReqMat(i)(j))
    }
  }

  // 写请求矩阵
  for (i <- 0 until masterCount) {
    for (j <- 0 until slaveCount) {
      val addrRange = slaveArea(j)
      val addr = io.masters(i).aw.bits.addr
      val inRange = addrRange.map { case (start, end) => addr >= start.U && addr < end.U }.reduce(_ || _)
      if (i == 0) {
        wReqMat(i)(j) := inRange && io.masters(i).aw.valid
      } else {
        // 检查是否有更高优先级的 master 已经请求了同一个 slave
        val higherPriorityReq = (0 until i).map(k => wReqMat(k)(j)).reduce(_ || _)
        wReqMat(i)(j) := inRange && io.masters(i).aw.valid && !higherPriorityReq
      }
    }
  }
  // 更新写连接寄存器
  for (i <- 0 until masterCount) {
    for (j <- 0 until slaveCount) {
      val shakeHand = wConMat(i)(j) && io.masters(i).b.valid && io.slaves(j).b.ready
      wConMatReg(i)(j) := Mux(shakeHand, false.B, wConMat(i)(j))
    }
  }
  // 写连接仲裁，slave 优先选择已连接的 master
  for (j <- 0 until slaveCount) {
    val slaveConnected = wConMatReg.map(_(j)).reduce(_ || _)
    for (i <- 0 until masterCount) {
      wConMat(i)(j) := Mux(slaveConnected, wConMatReg(i)(j), wReqMat(i)(j))
    }
  }

  // 连接 master 和 slave（使用寄存器值，避免组合回环）
  // slave → master
  for (i <- 0 until masterCount) {
    io.masters(i).ar.ready := io.slaves.zipWithIndex.map { case (s, j) => s.ar.ready && rConMatReg(i)(j) }
      .reduce(_ || _)
    io.masters(i).r.valid := io.slaves.zipWithIndex.map { case (s, j) => s.r.valid && rConMatReg(i)(j) }.reduce(_ || _)
    io.masters(i).r.bits.data := io.slaves.zipWithIndex.map { case (s, j) =>
      Fill(32, rConMatReg(i)(j)) & s.r.bits.data
    }.reduce(_ | _)
    io.masters(i).r.bits.resp := io.slaves.zipWithIndex.map { case (s, j) =>
      Fill(2, rConMatReg(i)(j)) & s.r.bits.resp
    }.reduce(_ | _)
    io.masters(i).aw.ready := io.slaves.zipWithIndex.map { case (s, j) => s.aw.ready && wConMatReg(i)(j) }
      .reduce(_ || _)
    io.masters(i).w.ready := io.slaves.zipWithIndex.map { case (s, j) => s.w.ready && wConMatReg(i)(j) }.reduce(_ || _)
    io.masters(i).b.valid := io.slaves.zipWithIndex.map { case (s, j) => s.b.valid && wConMatReg(i)(j) }.reduce(_ || _)
    io.masters(i).b.bits.resp := io.slaves.zipWithIndex.map { case (s, j) =>
      Fill(2, wConMatReg(i)(j)) & s.b.bits.resp
    }.reduce(_ | _)
  }
  // master → slave
  for (j <- 0 until slaveCount) {
    io.slaves(j).ar.bits.addr := io.masters.zipWithIndex.map { case (m, i) =>
      Fill(32, rConMatReg(i)(j)) & m.ar.bits.addr
    }
      .reduce(_ | _)
    io.slaves(j).ar.valid := io.masters.zipWithIndex.map { case (m, i) => m.ar.valid && rConMatReg(i)(j) }
      .reduce(_ || _)
    io.slaves(j).r.ready := io.masters.zipWithIndex.map { case (m, i) => m.r.ready && rConMatReg(i)(j) }.reduce(_ || _)
    io.slaves(j).aw.bits.addr := io.masters.zipWithIndex.map { case (m, i) =>
      Fill(32, wConMatReg(i)(j)) & m.aw.bits.addr
    }
      .reduce(_ | _)
    io.slaves(j).aw.valid := io.masters.zipWithIndex.map { case (m, i) => m.aw.valid && wConMatReg(i)(j) }
      .reduce(_ || _)
    io.slaves(j).w.bits.data := io.masters.zipWithIndex.map { case (m, i) =>
      Fill(32, wConMatReg(i)(j)) & m.w.bits.data
    }
      .reduce(_ | _)
    io.slaves(j).w.bits.strb := io.masters.zipWithIndex.map { case (m, i) => Fill(4, wConMatReg(i)(j)) & m.w.bits.strb }
      .reduce(_ | _)
    io.slaves(j).w.valid := io.masters.zipWithIndex.map { case (m, i) => m.w.valid && wConMatReg(i)(j) }.reduce(_ || _)
    io.slaves(j).b.ready := io.masters.zipWithIndex.map { case (m, i) => m.b.ready && wConMatReg(i)(j) }.reduce(_ || _)
  }
}
