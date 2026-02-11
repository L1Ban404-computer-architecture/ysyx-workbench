package rtl.riscv32e.soc

import chisel3._
import chisel3.util._

// ICacheConfig: 缓存配置参数
case class ICacheConfig(
  nWays:     Int = 1, // 关联度(1表示直接映射)
  addrWidth: Int = 32, // 地址宽度
  dataWidth: Int = 32, // 数据宽度
  bankSize:  Int = 4, // 数据块大小(单位: 字节)
  bankNum:   Int = 16 // 数据块数量
) {
  val bankSizeWidth: Int = log2Ceil(bankSize) // 数据块位宽
  val bankNumWidth:  Int = log2Ceil(bankNum) // 数据块索引位宽
}

// ICacheEntry: 缓存行条目结构
class ICacheEntry(
  implicit val config: ICacheConfig)
    extends Bundle {
  val tag = UInt((config.addrWidth - config.bankNumWidth - config.bankSizeWidth).W)
  val valid = Bool()
  val data = UInt(config.dataWidth.W)
}

class ICache(
  implicit val config: ICacheConfig)
    extends Module {
  val io = IO(new Bundle {
    val cpuReq = Flipped(new AXI4Bus)
    val memBus = new AXI4Bus
  })

  // ===== 信号初始化 =====
  io.cpuReq.slaveInit() // CPU请求侧（从设备）
  io.memBus.masterInit() // 内存总线侧（主设备）

  // ===== 缓存存储器 =====
  val cacheArray = RegInit(VecInit(Seq.fill(config.bankNum)(0.U.asTypeOf(new ICacheEntry))))
  val reqIndex = io.cpuReq.ar.bits.addr(config.bankSizeWidth + config.bankNumWidth - 1, config.bankSizeWidth)
  val reqTag = io.cpuReq.ar.bits.addr(config.addrWidth - 1, config.bankSizeWidth + config.bankNumWidth)
  val hit = cacheArray(reqIndex).valid && (cacheArray(reqIndex).tag === reqTag)

  // ===== 状态机 =====
  val sIdle :: sWaitResp :: Nil = Enum(2)
  val state = RegInit(sIdle)
  switch(state) {
    is(sIdle) {
      when(hit) {
        io.cpuReq.ar.ready := io.cpuReq.r.ready
        io.cpuReq.r.valid := io.cpuReq.ar.valid
        io.cpuReq.r.bits.data := cacheArray(reqIndex).data
        io.cpuReq.r.bits.resp := 0.U
        io.cpuReq.r.bits.last := true.B
        io.cpuReq.r.bits.id := 0.U
      }.otherwise {
        io.memBus.ar.valid := io.cpuReq.ar.valid
        io.memBus.ar.bits.addr := io.cpuReq.ar.bits.addr
        io.memBus.ar.bits.id := io.cpuReq.ar.bits.id
        io.memBus.ar.bits.len := 0.U
        io.memBus.ar.bits.size := 2.U // 4 bytes
        io.memBus.ar.bits.burst := 0.U
        state := Mux(io.memBus.ar.fire, sWaitResp, sIdle)
      }
    }
    is(sWaitResp) {
      io.memBus.r.ready := io.cpuReq.r.ready
      io.cpuReq.ar.ready := io.cpuReq.r.fire
      io.cpuReq.r.valid := io.memBus.r.valid
      io.cpuReq.r.bits.data := io.memBus.r.bits.data
      io.cpuReq.r.bits.resp := io.memBus.r.bits.resp
      io.cpuReq.r.bits.last := io.memBus.r.bits.last
      io.cpuReq.r.bits.id := io.memBus.r.bits.id
      cacheArray(reqIndex).tag := reqTag
      cacheArray(reqIndex).valid := true.B
      cacheArray(reqIndex).data := io.memBus.r.bits.data
      when(io.memBus.r.fire && io.memBus.r.bits.last) {
        state := sIdle
      }
    }
  }
}
