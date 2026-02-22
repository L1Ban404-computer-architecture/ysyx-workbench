package soc

import chisel3._
import chisel3.util._
import chiseltest._
import chiseltest.formal._
import org.scalatest.flatspec.AnyFlatSpec

class ICacheTest(
  implicit val config: ICacheConfig)
    extends Module {
  val io = IO(new Bundle {
    val cpuReq = Flipped(new AXI4Bus)
    val block1 = Input(Bool())
    val block2 = Input(Bool())
  })
  io.cpuReq.slaveInit() // 初始化CPU请求总线信号

  // ===== 共享存储器（用于模拟主存） =====
  val memSize = 128 // bytes
  val mem = Mem(memSize / 4, UInt(32.W))

  // ===== DUT: ICache模块 =====
  val dut = Module(new ICache)
  dut.io.cpuReq <> io.cpuReq
  val memBus = Wire(Flipped(new AXI4Bus))
  memBus.aw.ready := false.B
  memBus.w.ready := false.B
  memBus.b.valid := false.B
  memBus.b.bits.id := 0.U
  memBus.b.bits.resp := 0.U
  dut.io.memBus <> memBus

  // ===== 内存模型：为DUT的缓存缺失请求提供数据 =====
  // 获取DUT内存总线请求的地址，转换为存储器索引
  val dutMemAddr = dut.io.memBus.ar.bits.addr >> 2 // 转换为字地址
  val dutMemRData = mem(dutMemAddr)

  // 内存模型R通道状态机：确保valid拉高后保持到握手
  val sMemIdle :: sMemWait :: sMemResp :: Nil = Enum(3)
  val memState = RegInit(sMemIdle)
  val memRData = RegInit(0.U(config.dataWidth.W))

  switch(memState) {
    is(sMemIdle) {
      // AR握手时缓存地址和数据，进入等待状态
      when(dut.io.memBus.ar.valid && dut.io.memBus.ar.ready) {
        memRData := dutMemRData
        memState := sMemWait
      }
    }
    is(sMemWait) {
      // 等待block2拉低
      when(~io.block2) {
        memState := sMemResp
      }
    }
    is(sMemResp) {
      // 拉起valid，保持直到R握手完成
      when(dut.io.memBus.r.valid && dut.io.memBus.r.ready) {
        memState := sMemIdle
      }
    }
  }
  // 内存模型AR通道，mem具有随机阻塞
  memBus.ar.ready := (memState === sMemIdle) & ~io.block1

  // R通道信号输出
  // 只在sMemResp状态拉起valid，然后应用block2延迟
  memBus.r.valid := (memState === sMemResp)
  memBus.r.bits.data := memRData
  memBus.r.bits.resp := 0.U // OKAY
  memBus.r.bits.last := true.B
  memBus.r.bits.id := 0.U

  // ===== 同步与验证逻辑 =====
  // 计算当前AR请求对应的REF数据
  val arAddr = io.cpuReq.ar.bits.addr
  val arIndex = arAddr >> 2
  val currentRefData = mem(arIndex)

  // AR握手检测
  val arHandshake = io.cpuReq.ar.valid && io.cpuReq.ar.ready
  // R握手检测
  val rHandshake = io.cpuReq.r.valid && io.cpuReq.r.ready

  // 缓存REF数据：在AR握手的周期读出数据并保存
  val refDataReg = RegInit(0.U(config.dataWidth.W))
  when(arHandshake) {
    refDataReg := currentRefData
  }

  // 验证：在R握手的周期进行
  // 如果AR和R在同一周期握手（命中情况），用本周期读出的currentRefData
  // 否则用之前缓存的refDataReg（缺失情况）
  when(rHandshake) {
    val expectedData = Mux(arHandshake, currentRefData, refDataReg)
    assert(
      io.cpuReq.r.bits.data === expectedData,
      "ICache verification failed!\n" +
        "  Request Address: 0x%x\n" +
        "  DUT Data: 0x%x\n" +
        "  Expected Data: 0x%x\n",
      Mux(arHandshake, arAddr, 0.U),
      io.cpuReq.r.bits.data,
      expectedData
    )
  }
}

// 信号适配器：将形式化验证的非规范输入转化为标准AXI信号
class ICacheTestWithConstraints(
  implicit val config: ICacheConfig)
    extends Module {
  val io = IO(new Bundle {
    val cpuReq = Flipped(new AXI4Bus)
    val block1 = Input(Bool())
    val block2 = Input(Bool())
  })

  // ===== 采样所有输入信号，隔离形式化验证器的异步变化 =====
  val arValidSampled = RegNext(io.cpuReq.ar.valid)
  val arBitsSampled = RegNext(io.cpuReq.ar.bits)
  val rReadySampled = RegNext(io.cpuReq.r.ready)
  val block1Sampled = RegNext(io.block1)
  val block2Sampled = RegNext(io.block2)

  // ===== 创建DUT =====
  val dut = Module(new ICacheTest)
  val standardReq = Wire(new AXI4Bus)
  dut.io.cpuReq <> standardReq
  dut.io.block1 := block1Sampled
  dut.io.block2 := block2Sampled

  // ===== AR通道状态机，确保AXI协议合规 =====
  // valid一旦拉高就保持拉高，直到握手完成，期间数据不变
  val sArIdle :: sArValid :: Nil = Enum(2)
  val arState = RegInit(sArIdle)
  val arBitsStandard = RegInit(0.U.asTypeOf(standardReq.ar.bits))

  switch(arState) {
    is(sArIdle) {
      // 在空闲状态，等待新的有效请求
      when(arValidSampled) {
        arState := sArValid
        arBitsStandard := arBitsSampled
      }
    }
    is(sArValid) {
      // 在有效状态，保持valid信号拉高，直到握手完成
      when(dut.io.cpuReq.ar.ready) {
        arState := sArIdle
      }
    }
  }

  // ===== 连接规范化的信号 =====
  // AR通道：发送稳定且协议合规的请求
  standardReq.ar.valid := (arState === sArValid)
  standardReq.ar.bits := arBitsStandard
  standardReq.r.ready := rReadySampled
  standardReq.aw.valid := false.B
  standardReq.aw.bits := 0.U.asTypeOf(standardReq.aw.bits)
  standardReq.w.valid := false.B
  standardReq.w.bits := 0.U.asTypeOf(standardReq.w.bits)
  standardReq.b.ready := false.B

  // 反馈信号到外界
  io.cpuReq.ar.ready := dut.io.cpuReq.ar.ready
  io.cpuReq.r.valid := dut.io.cpuReq.r.valid
  io.cpuReq.r.bits := dut.io.cpuReq.r.bits
  io.cpuReq.aw.ready := dut.io.cpuReq.aw.ready
  io.cpuReq.w.ready := dut.io.cpuReq.w.ready
  io.cpuReq.b.valid := dut.io.cpuReq.b.valid
  io.cpuReq.b.bits := dut.io.cpuReq.b.bits
}

class FormalTest extends AnyFlatSpec with ChiselScalatestTester with Formal {
  implicit val config: ICacheConfig = ICacheConfig()
  "ICache with formal constraints" should "pass verification" in {
    verify(new ICacheTestWithConstraints, Seq(BoundedCheck(12), BtormcEngineAnnotation))
  }
}
