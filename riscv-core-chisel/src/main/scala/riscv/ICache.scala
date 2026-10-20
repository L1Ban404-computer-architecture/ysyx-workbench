package riscv

import chisel3._
import chisel3.util._

class ICacheStats extends Bundle {
  val requestCount = UInt(64.W)
  val hitCount = UInt(64.W)
  val hitResponseCount = UInt(64.W)
  val hitLatencyCycleSum = UInt(64.W)
  val missResponseCount = UInt(64.W)
  val missLatencyCycleSum = UInt(64.W)
}

class CacheLookup extends Bundle {
  val addr = UInt(32.W)
  val data = UInt(32.W)
  val hit = Bool()
}

/** Set-associative instruction cache with critical-word-first WRAP refills.
  *
  * Lookup, the CPU response, and the background line refill retain independent
  * lifetimes. A redirect drops old responses while allowing a refill to finish;
  * FENCE.I first drains them, then invalidates the array.
  */
class ICache(
    blockBytes: Int = 16,
    setCount: Int = 4,
    wayCount: Int = 2,
    replacement: String = "round-robin",
    axiId: Int = 0) extends Module {
  override def desiredName = s"ICache_B${blockBytes}_S${setCount}_W${wayCount}_" +
    replacement.replace('-', '_') + s"_ID${axiId}"
  require(isPow2(blockBytes) && blockBytes >= 4 && blockBytes <= 64)
  require(isPow2(setCount) && isPow2(wayCount))
  require(Set("fixed", "round-robin", "tree-plru").contains(replacement))
  require(axiId >= 0 && axiId < 16)

  val io = IO(new Bundle {
    val bus = Flipped(new CoreBusPort)
    val axi = new Axi4Port
    val flush = Input(Bool())
    val invalidate = Input(Bool())
    val stats = Output(new ICacheStats)
  })

  private val words = blockBytes / 4
  private val offsetBits = log2Ceil(blockBytes)
  private val setBits = log2Ceil(setCount)
  private val wordBits = log2Ceil(words)
  private val setWidth = math.max(1, setBits)
  private val wordWidth = math.max(1, wordBits)
  private val wayWidth = math.max(1, log2Ceil(wayCount))
  private val tagWidth = 32 - offsetBits - setBits
  private val depth = setCount * words
  private val dataWidth = math.max(1, log2Ceil(depth))

  private def setOf(addr: UInt): UInt =
    if (setCount == 1) 0.U(setWidth.W) else addr(offsetBits + setBits - 1, offsetBits)
  private def wordOf(addr: UInt): UInt =
    if (words == 1) 0.U(wordWidth.W) else addr(offsetBits - 1, 2)
  private def tagOf(addr: UInt): UInt = addr(31, offsetBits + setBits)
  private def dataIndex(set: UInt, word: UInt): UInt =
    (set * words.U + word)(dataWidth - 1, 0)

  val valid = RegInit(VecInit(Seq.fill(wayCount)(VecInit(Seq.fill(setCount)(false.B)))))
  val tags = Seq.fill(wayCount)(Mem(setCount, UInt(tagWidth.W)))
  val data = Seq.fill(wayCount)(Mem(depth, UInt(32.W)))

  val lookup = Module(new Queue(new CacheLookup, 1, pipe = true) {
    override def desiredName = ICache.this.desiredName + "_LookupBuffer"
  })
  val lookupValid = lookup.io.deq.valid
  val lookupAddr = lookup.io.deq.bits.addr
  val lookupData = lookup.io.deq.bits.data
  val lookupHit = lookup.io.deq.bits.hit
  val lookupReady = Wire(Bool())
  val lookupSpace = lookup.io.enq.ready

  val idle :: sendAddress :: receiveData :: Nil = Enum(3)
  val missState = RegInit(idle)
  val beatAddr = RegInit(0.U(32.W))
  val beat = RegInit(0.U(wordWidth.W))
  val refillError = RegInit(false.B)
  val response = Module(new Queue(new CoreResponse, 1, pipe = true) {
    override def desiredName = ICache.this.desiredName + "_ResponseBuffer"
  })
  val missResponseValid = response.io.deq.valid
  val missResponse = response.io.deq.bits
  val missPending = RegInit(false.B)
  val dropMiss = RegInit(false.B)
  val refillWay = RegInit(0.U(wayWidth.W))
  val wayLocked = RegInit(false.B)
  val invalidatePending = RegInit(false.B)

  val missRequestValid = lookupValid && !lookupHit && !io.flush
  val missRequestReady = missState === idle && !missResponseValid
  val missRequestFire = missRequestValid && missRequestReady
  val missResponseReady = io.bus.rsp.ready || io.flush || dropMiss
  val missResponseFire = missResponseValid && missResponseReady
  val refilling = missState =/= idle || missRequestFire
  val refillAddr = Mux(missState === idle, lookupAddr, beatAddr)
  val refillStart = refilling && !wayLocked
  val refillSet = setOf(refillAddr)
  val refillWord = wordOf(refillAddr)
  val refillTag = tagOf(refillAddr)

  val expectedLast = beat === (words - 1).U
  val beatError = io.axi.r.bits.resp =/= 0.U || io.axi.r.bits.id =/= axiId.U ||
    io.axi.r.bits.last =/= expectedLast
  val burstDone = io.axi.r.bits.last || expectedLast
  val refillDone = io.axi.r.fire && burstDone
  val invalidateApply = invalidatePending && !lookupValid && !refilling
  val invalidateBlock = io.invalidate || invalidatePending
  invalidatePending := io.invalidate || (invalidatePending && !invalidateApply)

  val requestSet = setOf(io.bus.req.bits.addr)
  val requestWord = wordOf(io.bus.req.bits.addr)
  val requestTag = tagOf(io.bus.req.bits.addr)
  val hits = VecInit((0 until wayCount).map { way =>
    io.bus.req.valid && !invalidateBlock && valid(way)(requestSet) &&
      tags(way)(requestSet) === requestTag
  })
  val hit = hits.asUInt.orR
  val hitData = Mux1H(hits, data.map(_(dataIndex(requestSet, requestWord))))
  val refillConflict = refilling &&
    (io.bus.req.bits.addr >> offsetBits) === (refillAddr >> offsetBits)
  io.bus.req.ready := lookupSpace && !refillConflict && !invalidateBlock

  // One-entry library queues implement the elastic lookup and first-word buffers.
  lookup.io.enq.valid := io.bus.req.valid && !refillConflict && !invalidateBlock
  lookup.io.enq.bits.addr := io.bus.req.bits.addr
  lookup.io.enq.bits.data := hitData
  lookup.io.enq.bits.hit := hit
  lookup.io.deq.ready := lookupReady
  val lookupIsHit = lookupValid && lookupHit
  io.bus.rsp.valid := !io.flush && (lookupIsHit || (missResponseValid && !dropMiss))
  io.bus.rsp.bits.rdata := Mux(lookupIsHit, lookupData, missResponse.rdata)
  io.bus.rsp.bits.error := !lookupIsHit && missResponse.error
  lookupReady := io.bus.rsp.fire || io.flush

  when(missResponseFire) {
    missPending := false.B
    dropMiss := false.B
  }.elsewhen(missRequestFire) {
    missPending := true.B
  }.elsewhen(io.flush && missPending) {
    dropMiss := true.B
  }

  io.axi.aw.valid := false.B
  io.axi.aw.bits := 0.U.asTypeOf(new AxiAddress)
  io.axi.w.valid := false.B
  io.axi.w.bits := 0.U.asTypeOf(new AxiWrite)
  io.axi.b.ready := false.B
  io.axi.ar.valid := missState === sendAddress
  io.axi.ar.bits.addr := beatAddr
  io.axi.ar.bits.id := axiId.U
  io.axi.ar.bits.len := (words - 1).U
  io.axi.ar.bits.size := 2.U
  io.axi.ar.bits.burst := (if (words == 1) 1 else 2).U
  io.axi.r.ready := missState === receiveData

  val pushResponse = io.axi.r.fire && beat === 0.U
  response.io.enq.valid := pushResponse
  response.io.enq.bits.rdata := Mux(beatError, 0.U, io.axi.r.bits.data)
  response.io.enq.bits.error := beatError
  response.io.deq.ready := missResponseReady
  switch(missState) {
    is(idle) {
      when(missRequestFire) {
        missState := sendAddress
        beatAddr := lookupAddr
        beat := 0.U
        refillError := false.B
      }
    }
    is(sendAddress) { when(io.axi.ar.fire) { missState := receiveData } }
    is(receiveData) {
      when(io.axi.r.fire) {
        refillError := refillError || beatError
        when(burstDone) { missState := idle }.otherwise {
          beatAddr := (beatAddr & (~(blockBytes - 1).U(32.W))) |
            ((beatAddr + 4.U) & (blockBytes - 1).U(32.W))
          beat := beat + 1.U
        }
      }
    }
  }

  val fullVictim = WireDefault(0.U(wayWidth.W))
  val victim = Wire(UInt(wayWidth.W))
  val setValid = VecInit((0 until wayCount).map(way => valid(way)(refillSet))).asUInt
  victim := Mux(setValid.andR, fullVictim, PriorityEncoder(~setValid))

  if (wayCount > 1 && replacement == "round-robin") {
    val nextWay = RegInit(VecInit(Seq.fill(setCount)(0.U(wayWidth.W))))
    fullVictim := nextWay(refillSet)
    when(refillStart) {
      nextWay(refillSet) := Mux(victim === (wayCount - 1).U, 0.U, victim + 1.U)
    }
  } else if (wayCount > 1 && replacement == "tree-plru") {
    val levels = log2Ceil(wayCount)
    val trees = RegInit(VecInit(Seq.fill(setCount)(0.U((wayCount - 1).W))))
    val nodeWidth = math.max(1, log2Ceil(wayCount - 1))
    var node: UInt = 0.U(nodeWidth.W)
    var selected: UInt = 0.U(wayWidth.W)
    for (level <- 0 until levels) {
      val direction = if (level == 0) trees(refillSet)(0) else trees(refillSet)(node)
      selected = (selected << 1) | direction
      node = (node * 2.U + 1.U + direction)(nodeWidth - 1, 0)
    }
    fullVictim := selected

    def touched(tree: UInt, accessed: UInt): UInt = {
      val updated = Wire(Vec(wayCount - 1, Bool()))
      for (level <- 0 until levels; index <- 0 until (1 << level)) {
        val treeNode = (1 << level) - 1 + index
        val span = wayCount >> level
        val lo = index * span
        val mid = lo + span / 2
        val hi = lo + span
        val inSubtree = accessed(hi - 1, lo).orR
        val right = accessed(hi - 1, mid).orR
        updated(treeNode) := Mux(inSubtree, !right, tree(treeNode))
      }
      updated.asUInt
    }
    when(io.bus.req.fire && hit) {
      trees(requestSet) := touched(trees(requestSet), hits.asUInt)
    }
    when(refillStart) {
      trees(refillSet) := touched(trees(refillSet), UIntToOH(victim, wayCount))
    }
  }

  when(refillStart) {
    refillWay := victim
    wayLocked := true.B
  }.elsewhen(refillDone) { wayLocked := false.B }
  for (way <- 0 until wayCount) {
    when(refillStart && victim === way.U) { tags(way).write(refillSet, refillTag) }
    when(io.axi.r.fire && refillWay === way.U) {
      data(way).write(dataIndex(refillSet, refillWord), io.axi.r.bits.data)
    }
    when(invalidateApply) {
      for (set <- 0 until setCount) { valid(way)(set) := false.B }
    }.elsewhen(refillStart) {
      when(victim === way.U) { valid(way)(refillSet) := false.B }
    }.elsewhen(refillDone && !refillError && !beatError) {
      when(refillWay === way.U) { valid(way)(refillSet) := true.B }
    }
  }

  val stats = RegInit(0.U.asTypeOf(new ICacheStats))
  val cycle = RegInit(0.U(64.W))
  val requestCycle = RegInit(0.U(64.W))
  val requestAccepted = RegNext(io.bus.req.fire, false.B)
  val responseSeen = RegInit(false.B)
  val sampleResponse = io.bus.rsp.valid && lookupValid && !responseSeen
  cycle := cycle + 1.U
  when(requestAccepted) {
    stats.requestCount := stats.requestCount + 1.U
    when(lookupHit) { stats.hitCount := stats.hitCount + 1.U }
  }
  when(sampleResponse) {
    when(lookupHit) {
      stats.hitResponseCount := stats.hitResponseCount + 1.U
      stats.hitLatencyCycleSum := stats.hitLatencyCycleSum + (cycle - requestCycle)
    }.otherwise {
      stats.missResponseCount := stats.missResponseCount + 1.U
      stats.missLatencyCycleSum := stats.missLatencyCycleSum + (cycle - requestCycle)
    }
  }
  when(io.bus.req.fire) {
    requestCycle := cycle
    responseSeen := false.B
  }.elsewhen(lookupValid && lookupReady) { responseSeen := false.B }
    .elsewhen(sampleResponse) { responseSeen := true.B }
  io.stats := stats

  assert(!io.axi.r.fire || wayLocked, "refill data must follow line allocation")
  assert(!pushResponse || !missResponseValid || missResponseReady,
    "critical-word response storage must be available")
  assert(PopCount(hits) <= 1.U, "cache tags must be unique within a set")
}
