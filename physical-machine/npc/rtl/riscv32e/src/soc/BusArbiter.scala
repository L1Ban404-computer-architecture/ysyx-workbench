package rtl.riscv32e.soc

import chisel3._
import chisel3.util._

class AXI4LiteBus extends Bundle {
  // AXI4-Lite Master Read Address Channel
  val ar = new Bundle {
    val addr = Output(UInt(32.W))
    val valid = Output(Bool())
    val ready = Input(Bool())
  }
  // AXI4-Lite Master Read Data Channel
  val r = new Bundle {
    val data = Input(UInt(32.W))
    val valid = Input(Bool())
    val ready = Output(Bool())
  }
  // AXI4-Lite Master Write Address Channel
  val aw = new Bundle {
    val addr = Output(UInt(32.W))
    val valid = Output(Bool())
    val ready = Input(Bool())
  }
  // AXI4-Lite Master Write Data Channel
  val w = new Bundle {
    val data = Output(UInt(32.W))
    val strb = Output(UInt(4.W))
    val valid = Output(Bool())
    val ready = Input(Bool())
  }
  // AXI4-Lite Master Write Response Channel
  val b = new Bundle {
    val valid = Input(Bool())
    val ready = Output(Bool())
  }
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
  val rConMatReg = Wire(msMatrix)
  val rConMatRegReg = RegInit(0.U.asTypeOf(msMatrix))
  val wReqMat = Wire(msMatrix)
  val wConMatReg = Wire(msMatrix)
  val wConMatRegReg = RegInit(0.U.asTypeOf(msMatrix))

  // 读请求矩阵
  for (i <- 0 until masterCount) {
    for (j <- 0 until slaveCount) {
      val addrRange = slaveArea(j)
      val addr = io.masters(i).ar.addr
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
      val shakeHand = rConMatReg(i)(j) && io.masters(i).r.valid && io.slaves(j).r.ready
      rConMatRegReg(i)(j) := Mux(shakeHand, false.B, rConMatReg(i)(j))
    }
  }
  // 读连接仲裁，slave 优先选择已连接的 master
  for (j <- 0 until slaveCount) {
    val slaveConnected = rConMatRegReg.map(_(j)).reduce(_ || _)
    for (i <- 0 until masterCount) {
      rConMatReg(i)(j) := Mux(slaveConnected, rConMatRegReg(i)(j), rReqMat(i)(j))
    }
  }

  // 写请求矩阵
  for (i <- 0 until masterCount) {
    for (j <- 0 until slaveCount) {
      val addrRange = slaveArea(j)
      val addr = io.masters(i).aw.addr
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
      val shakeHand = wConMatReg(i)(j) && io.masters(i).b.valid && io.slaves(j).b.ready
      wConMatRegReg(i)(j) := Mux(shakeHand, false.B, wConMatReg(i)(j))
    }
  }
  // 写连接仲裁，slave 优先选择已连接的 master
  for (j <- 0 until slaveCount) {
    val slaveConnected = wConMatRegReg.map(_(j)).reduce(_ || _)
    for (i <- 0 until masterCount) {
      wConMatReg(i)(j) := Mux(slaveConnected, wConMatRegReg(i)(j), wReqMat(i)(j))
    }
  }

  // 连接 master 和 slave
  // slave → master（手动与或门）
  for (i <- 0 until masterCount) {
    io.masters(i).ar.ready := io.slaves.zipWithIndex.map { case (s, j) => s.ar.ready && rConMatReg(i)(j) }
      .reduce(_ || _)
    io.masters(i).r.valid := io.slaves.zipWithIndex.map { case (s, j) => s.r.valid && rConMatReg(i)(j) }.reduce(_ || _)
    io.masters(i).r.data := io.slaves.zipWithIndex.map { case (s, j) => Fill(32, rConMatReg(i)(j)) & s.r.data }
      .reduce(_ | _)
    io.masters(i).aw.ready := io.slaves.zipWithIndex.map { case (s, j) => s.aw.ready && wConMatReg(i)(j) }
      .reduce(_ || _)
    io.masters(i).w.ready := io.slaves.zipWithIndex.map { case (s, j) => s.w.ready && wConMatReg(i)(j) }.reduce(_ || _)
    io.masters(i).b.valid := io.slaves.zipWithIndex.map { case (s, j) => s.b.valid && wConMatReg(i)(j) }.reduce(_ || _)
  }
  // master → slave（手动与或门）
  for (j <- 0 until slaveCount) {
    io.slaves(j).ar.addr := io.masters.zipWithIndex.map { case (m, i) => Fill(32, rConMatReg(i)(j)) & m.ar.addr }
      .reduce(_ | _)
    io.slaves(j).ar.valid := io.masters.zipWithIndex.map { case (m, i) => m.ar.valid && rConMatReg(i)(j) }
      .reduce(_ || _)
    io.slaves(j).r.ready := io.masters.zipWithIndex.map { case (m, i) => m.r.ready && rConMatReg(i)(j) }.reduce(_ || _)
    io.slaves(j).aw.addr := io.masters.zipWithIndex.map { case (m, i) => Fill(32, wConMatReg(i)(j)) & m.aw.addr }
      .reduce(_ | _)
    io.slaves(j).aw.valid := io.masters.zipWithIndex.map { case (m, i) => m.aw.valid && wConMatReg(i)(j) }
      .reduce(_ || _)
    io.slaves(j).w.data := io.masters.zipWithIndex.map { case (m, i) => Fill(32, wConMatReg(i)(j)) & m.w.data }
      .reduce(_ | _)
    io.slaves(j).w.strb := io.masters.zipWithIndex.map { case (m, i) => Fill(4, wConMatReg(i)(j)) & m.w.strb }
      .reduce(_ | _)
    io.slaves(j).w.valid := io.masters.zipWithIndex.map { case (m, i) => m.w.valid && wConMatReg(i)(j) }.reduce(_ || _)
    io.slaves(j).b.ready := io.masters.zipWithIndex.map { case (m, i) => m.b.ready && wConMatReg(i)(j) }.reduce(_ || _)
  }
}
