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
  val rConMat = Wire(msMatrix)
  val rConMatReg = RegInit(0.U.asTypeOf(msMatrix))
  val wReqMat = Wire(msMatrix)
  val wConMat = Wire(msMatrix)
  val wConMatReg = RegInit(0.U.asTypeOf(msMatrix))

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

  // 连接 master 和 slave
  // slave → master
  for (i <- 0 until masterCount) {
    val rSel = (0 until slaveCount).map(j => rConMat(i)(j)) // 读连接选择
    val wSel = (0 until slaveCount).map(j => wConMat(i)(j)) // 写连接选择
    io.masters(i).ar.ready := Mux1H(rSel, io.slaves.map(_.ar.ready))
    io.masters(i).r.valid := Mux1H(rSel, io.slaves.map(_.r.valid))
    io.masters(i).r.data := Mux1H(rSel, io.slaves.map(_.r.data))
    io.masters(i).aw.ready := Mux1H(wSel, io.slaves.map(_.aw.ready))
    io.masters(i).w.ready := Mux1H(wSel, io.slaves.map(_.w.ready))
    io.masters(i).b.valid := Mux1H(wSel, io.slaves.map(_.b.valid))
  }
  // master → slave
  for (j <- 0 until slaveCount) {
    val rSel = (0 until masterCount).map(i => rConMat(i)(j)) // 读连接选择
    val wSel = (0 until masterCount).map(i => wConMat(i)(j)) // 写连接选择
    io.slaves(j).ar.addr := Mux1H(rSel, io.masters.map(_.ar.addr))
    io.slaves(j).ar.valid := Mux1H(rSel, io.masters.map(_.ar.valid))
    io.slaves(j).r.ready := Mux1H(rSel, io.masters.map(_.r.ready))
    io.slaves(j).aw.addr := Mux1H(wSel, io.masters.map(_.aw.addr))
    io.slaves(j).aw.valid := Mux1H(wSel, io.masters.map(_.aw.valid))
    io.slaves(j).w.data := Mux1H(wSel, io.masters.map(_.w.data))
    io.slaves(j).w.strb := Mux1H(wSel, io.masters.map(_.w.strb))
    io.slaves(j).w.valid := Mux1H(wSel, io.masters.map(_.w.valid))
    io.slaves(j).b.ready := Mux1H(wSel, io.masters.map(_.b.ready))
  }
}
