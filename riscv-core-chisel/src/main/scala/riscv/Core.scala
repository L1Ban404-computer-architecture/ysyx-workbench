package riscv

import chisel3._
import chisel3.util._

/** Five-stage, in-order RV32I/E core. Only WB changes architectural state. */
class RiscvCore(rve: Boolean = true) extends Module {
  val io = IO(new Bundle {
    val bootPc = Input(UInt(32.W))
    val imem = new CoreBusPort
    val dmem = new CoreBusPort
    val flush = Output(Bool())
    val invalidate = Output(Bool())
    val retire = Output(new Retire)
    val performance = Output(new Performance)
  })
  // The standalone CoreBus/retirement ABI remains visible inside the SoC.
  dontTouch(io)
  val wbRedirect = Wire(Bool())
  val exRedirect = Wire(Bool())
  val redirect = wbRedirect || exRedirect
  val redirectTarget = Wire(UInt(32.W))
  val invalidate = WireDefault(false.B)
  io.invalidate := invalidate
  io.flush := RegNext(redirect, false.B)

  val ifId = Module(new Queue(new FetchPacket, 2, pipe = false, flow = false, hasFlush = true))
  ifId.io.flush.get := redirect
  val idEx = Pipeline(new DecodePacket, wbRedirect)
  val exMem = Pipeline(new MemoryPacket, wbRedirect)
  val memWb = Pipeline(new CommitPacket, false.B)
  val x = idEx.io.deq.bits
  val m = exMem.io.deq.bits
  val w = memWb.io.deq.bits
  val xValid = idEx.io.deq.valid && !wbRedirect
  val mValid = exMem.io.deq.valid && !wbRedirect

  // WB: CSR read-modify-write and synchronous traps share a single commit point.
  val csr = Module(new CsrFile)
  csr.io.readIndex := w.csrIndex
  val trap = w.exception.valid
  val normal = !trap && !w.isMret
  val csrInstruction = w.csrCmd =/= CsrCmd.None
  val wbData = Mux(csrInstruction, csr.io.readData, w.value)
  val wbWrite = memWb.io.deq.valid && normal && w.write && (w.ready || csrInstruction)
  wbRedirect := memWb.io.deq.valid && !normal
  val wbTarget = Mux(trap, csr.io.state.mtvec, csr.io.state.mepc)
  memWb.io.deq.ready := true.B
  csr.io.commit := 0.U.asTypeOf(new CsrCommit)
  csr.io.commit.index := w.csrIndex
  csr.io.commit.wdata := MuxLookup(w.csrCmd.asUInt, w.value)(Seq(
    CsrCmd.Rs.asUInt -> (csr.io.readData | w.value),
    CsrCmd.Rc.asUInt -> (csr.io.readData & ~w.value)))
  csr.io.commit.trapEpc := w.trace.pc
  csr.io.commit.trapCause := w.exception.cause
  csr.io.commit.trapTval := w.exception.tval
  when(memWb.io.deq.valid) {
    when(trap) { csr.io.commit.op := CsrCommitOp.Trap }
      .elsewhen(w.isMret) { csr.io.commit.op := CsrCommitOp.Mret }
      .elsewhen(csrInstruction && w.csrWrite) { csr.io.commit.op := CsrCommitOp.Write }
  }
  val registers = Reg(Vec(if (rve) 16 else 32, UInt(32.W)))
  when(wbWrite && w.rd =/= 0.U) { registers(w.rd(if (rve) 3 else 4, 0)) := wbData }

  // MEM: hold EX/MEM metadata until the response transfers to MEM/WB.
  val outstanding = RegInit(false.B)
  val address = m.commit.value
  io.dmem.req.valid := mValid && m.memory && !outstanding
  io.dmem.req.bits.addr := address
  io.dmem.req.bits.write := m.write
  io.dmem.req.bits.size := m.size
  io.dmem.req.bits.wdata := Mux(m.write, MuxLookup(m.size, m.wdata)(Seq(
    0.U -> Fill(4, m.wdata(7, 0)), 1.U -> Fill(2, m.wdata(15, 0)))), 0.U)
  io.dmem.rsp.ready := mValid && m.memory && memWb.io.enq.ready
  when(io.dmem.rsp.fire) { outstanding := false.B }
    .elsewhen(io.dmem.req.fire) { outstanding := true.B }
  val shifted = io.dmem.rsp.bits.rdata >> (address(1, 0) << 3)
  val loaded = MuxLookup(m.size, shifted)(Seq(
    0.U -> Cat(Fill(24, m.signExt && shifted(7)), shifted(7, 0)),
    1.U -> Cat(Fill(16, m.signExt && shifted(15)), shifted(15, 0))))
  val completed = WireDefault(m.commit)
  when(m.memory) {
    when(io.dmem.rsp.bits.error && !m.commit.exception.valid) {
      completed.exception.valid := true.B
      completed.exception.cause := Mux(m.write, 7.U, 5.U)
      completed.exception.tval := address
    }
    when(completed.exception.valid) {
      completed.write := false.B
      completed.ready := false.B
      completed.value := 0.U
    }.elsewhen(!m.write && m.commit.write) {
      completed.ready := true.B
      completed.value := loaded
    }
  }
  completed.trace.memOp := Mux(m.memory, Mux(m.write, 2.U, 1.U), 0.U)
  completed.trace.memSize := m.size
  completed.trace.memAddr := address
  completed.trace.memData := Mux(m.memory && !m.write,
    Mux(completed.exception.valid, 0.U, loaded), m.wdata)
  val memValid = mValid && (!m.memory || io.dmem.rsp.valid)
  memWb.io.enq.valid := memValid
  memWb.io.enq.bits := completed
  exMem.io.deq.ready := !wbRedirect && Mux(m.memory, io.dmem.rsp.fire, memWb.io.enq.ready)

  // EX: arithmetic, control flow and address checks. FENCE.I drains older work.
  val d = x.decoded
  val a = Mux(d.opAPc, x.fetch.trace.pc, x.a)
  val b = Mux(d.opBImm, d.imm, x.b)
  val result = Datapath.alu(d.aluOp, a, b)
  val taken = Datapath.branchTaken(d.branchOp, x.a, x.b)
  val target = Datapath.branchTarget(d.branchOp, result)
  val pc4 = x.fetch.trace.pc + 4.U
  val fenceWait = !x.fetch.exception.valid && d.fenceI &&
    (exMem.io.deq.valid || memWb.io.deq.valid)
  val exValid = xValid && !fenceWait
  val exFire = exValid && exMem.io.enq.ready
  val executed = WireDefault(0.U.asTypeOf(new MemoryPacket))
  executed.commit.trace := x.fetch.trace
  executed.commit.exception := x.fetch.exception
  val misaligned = MuxLookup(d.memSize, true.B)(Seq(
    0.U -> false.B, 1.U -> result(0), 2.U -> result(1, 0).orR))
  when(!x.fetch.exception.valid) {
    when(taken && target(1, 0).orR) {
      executed.commit.exception.valid := true.B
      executed.commit.exception.cause := 0.U
      executed.commit.exception.tval := target
    }.elsewhen(d.memCmd =/= MemCmd.None && misaligned) {
      executed.commit.exception.valid := true.B
      executed.commit.exception.cause := Mux(d.memCmd === MemCmd.Store, 6.U, 4.U)
      executed.commit.exception.tval := result
    }
  }
  val exFault = executed.commit.exception.valid
  executed.commit.rd := d.rd
  executed.commit.write := d.wbSel =/= WbSel.None && d.rd =/= 0.U && !exFault
  executed.commit.ready := d.wbSel === WbSel.Alu || d.wbSel === WbSel.Pc4
  executed.commit.value := MuxLookup(d.wbSel.asUInt, result)(Seq(
    WbSel.Pc4.asUInt -> pc4,
    WbSel.Csr.asUInt -> Mux(d.csrUseImm, d.imm, x.a)))
  executed.commit.isMret := d.systemOp === SystemOp.Mret
  executed.commit.csrCmd := d.csrCmd
  executed.commit.csrIndex := d.csrIndex
  executed.commit.csrWrite := d.csrWrite
  executed.commit.trace.redirect := taken && !exFault && target =/= pc4
  executed.commit.trace.target := target
  executed.memory := d.memCmd =/= MemCmd.None && !exFault
  executed.write := d.memCmd === MemCmd.Store
  executed.size := d.memSize
  executed.signExt := d.memSignExt
  executed.wdata := x.b
  exMem.io.enq.valid := exValid
  exMem.io.enq.bits := executed
  idEx.io.deq.ready := exMem.io.enq.ready && !fenceWait && !wbRedirect
  exRedirect := exFire && !exFault && ((x.fetch.predicted =/= taken) || d.fenceI)
  invalidate := exFire && !exFault && d.fenceI
  redirectTarget := Mux(wbRedirect, wbTarget, Mux(taken && !d.fenceI, target, pc4))

  // ID: nearest producer wins; waiting load/CSR producers prevent older bypass.
  val decode = Module(new Decode(rve))
  decode.io.instr := ifId.io.deq.bits.trace.instr
  val dec = decode.io.decoded
  def source(used: Bool, addr: UInt): (UInt, Bool) = {
    val base = Mux(addr === 0.U, 0.U, registers(addr(if (rve) 3 else 4, 0)))
    val exProducer = xValid && !x.fetch.exception.valid &&
      d.wbSel =/= WbSel.None && d.rd =/= 0.U && d.rd === addr
    val memProducer = mValid && m.commit.write && m.commit.rd === addr
    val wbProducer = wbWrite && w.rd === addr
    val value = Mux(exProducer, executed.commit.value,
      Mux(memProducer, completed.value, Mux(wbProducer, wbData, base)))
    val available = Mux(exProducer, exValid && executed.commit.write && executed.commit.ready,
      Mux(memProducer, memValid && completed.write && completed.ready, true.B))
    (Mux(used && addr =/= 0.U, value, base), used && addr =/= 0.U && !available)
  }
  val (rs1, stall1) = source(dec.rs1Used, dec.rs1)
  val (rs2, stall2) = source(dec.rs2Used, dec.rs2)
  val decoded = WireDefault(0.U.asTypeOf(new DecodePacket))
  decoded.fetch := ifId.io.deq.bits
  decoded.decoded := dec
  decoded.a := rs1
  decoded.b := rs2
  when(!ifId.io.deq.bits.exception.valid) {
    when(dec.illegal) {
      decoded.fetch.exception.valid := true.B
      decoded.fetch.exception.cause := 2.U
      decoded.fetch.exception.tval := ifId.io.deq.bits.trace.instr
    }.elsewhen(dec.systemOp === SystemOp.Ecall || dec.systemOp === SystemOp.Ebreak) {
      decoded.fetch.exception.valid := true.B
      decoded.fetch.exception.cause := Mux(dec.systemOp === SystemOp.Ecall, 11.U, 3.U)
      decoded.fetch.exception.tval := 0.U
    }
  }
  val sourceStall = stall1 || stall2
  idEx.io.enq.valid := ifId.io.deq.valid && !sourceStall && !redirect
  idEx.io.enq.bits := decoded
  ifId.io.deq.ready := idEx.io.enq.ready && !sourceStall && !redirect

  // IF: one outstanding request, tagged with PC, prediction and observation ID.
  val pc = Reg(UInt(32.W))
  when(reset.asBool) { pc := io.bootPc }
  val predictor = Module(new BranchPredictor)
  predictor.io.pc := pc
  predictor.io.invalidate := invalidate
  predictor.io.update.valid := exFire && !exFault
  predictor.io.update.bits.pc := x.fetch.trace.pc
  predictor.io.update.bits.target := result
  predictor.io.update.bits.branch := d.branchOp
  predictor.io.update.bits.backward := d.imm(31)
  io.imem.req.valid := !reset.asBool
  io.imem.req.bits := 0.U.asTypeOf(new CoreRequest)
  io.imem.req.bits.addr := pc
  io.imem.req.bits.size := 2.U
  val pendingPc = Reg(UInt(32.W))
  val pendingPrediction = Reg(Bool())
  val pendingId = Reg(UInt(64.W))
  val nextId = RegInit(1.U(64.W))
  when(io.imem.req.fire) {
    nextId := nextId + 1.U
    when(!redirect) {
      pendingPc := pc
      pendingPrediction := predictor.io.taken
      pendingId := nextId
    }
  }
  when(!reset.asBool) {
    when(redirect) { pc := redirectTarget }
      .elsewhen(io.imem.req.fire) { pc := Mux(predictor.io.taken, predictor.io.target, pc + 4.U) }
  }
  io.imem.rsp.ready := redirect || ifId.io.enq.ready
  ifId.io.enq.valid := io.imem.rsp.valid && !redirect
  val fetched = WireDefault(0.U.asTypeOf(new FetchPacket))
  fetched.trace.pc := pendingPc
  fetched.trace.instr := io.imem.rsp.bits.rdata
  fetched.trace.instid := pendingId
  fetched.trace.category := classify(io.imem.rsp.bits.rdata, io.imem.rsp.bits.error)
  fetched.predicted := pendingPrediction
  fetched.exception.valid := io.imem.rsp.bits.error
  fetched.exception.cause := 1.U
  fetched.exception.tval := pendingPc
  ifId.io.enq.bits := fetched

  // Retirement observation and performance stay separate from functional control.
  io.retire := 0.U.asTypeOf(new Retire)
  io.retire.valid := memWb.io.deq.valid
  io.retire.pc := w.trace.pc
  io.retire.instr := w.trace.instr
  io.retire.instid := w.trace.instid
  io.retire.redirect_valid := wbRedirect || w.trace.redirect
  io.retire.redirect_target := Mux(wbRedirect, wbTarget, w.trace.target)
  io.retire.mem_op := Mux(normal, w.trace.memOp, 0.U)
  io.retire.mem_size := w.trace.memSize
  io.retire.mem_addr := w.trace.memAddr
  io.retire.mem_data := w.trace.memData
  io.retire.gpr_we := wbWrite
  io.retire.gpr_waddr := Mux(wbWrite, w.rd, 0.U)
  io.retire.gpr_wdata := Mux(wbWrite, wbData, 0.U)
  io.retire.mstatus := csr.io.nextState.mstatus
  io.retire.mtvec := csr.io.nextState.mtvec
  io.retire.mepc := csr.io.nextState.mepc
  io.retire.mcause := csr.io.nextState.mcause
  io.retire.mtval := csr.io.nextState.mtval
  val stats = RegInit(0.U.asTypeOf(new Performance))
  io.performance := stats
  stats.cycle_count := stats.cycle_count + 1.U
  def count(value: UInt, event: Bool): Unit = { when(event) { value := value + 1.U } }
  count(stats.instret_count, memWb.io.deq.valid)
  count(stats.redirect_count, redirect)
  val idStall = ifId.io.deq.valid && !ifId.io.deq.ready && !redirect
  val exStall = exValid && !exMem.io.enq.ready && !wbRedirect
  val memStall = mValid && !exMem.io.deq.ready && !wbRedirect
  count(stats.if_local_stall_cycle_count, ifId.io.deq.ready && !ifId.io.deq.valid && !redirect)
  for (i <- 0 until 7) {
    count(stats.class_instret_count(i), memWb.io.deq.valid && w.trace.category === i.U)
    count(stats.class_id_local_stall_cycle_count(i), idStall && !exStall && ifId.io.deq.bits.trace.category === i.U)
    count(stats.class_ex_local_stall_cycle_count(i), exStall && !memStall && x.fetch.trace.category === i.U)
    count(stats.class_mem_local_stall_cycle_count(i), memStall && m.commit.trace.category === i.U)
  }
  observeBus(io.imem, io.flush, stats.imem, stats.cycle_count)
  observeBus(io.dmem, false.B, stats.dmem, stats.cycle_count)

  def classify(instr: UInt, fault: Bool): UInt = Mux(fault, 6.U,
    MuxLookup(instr(6, 0), 6.U)(Seq(0x33,0x13,0x37,0x17).map(_.U -> 0.U) ++
      Seq(0x03.U -> 1.U, 0x23.U -> 2.U, 0x63.U -> 3.U, 0x6f.U -> 4.U,
        0x67.U -> 4.U, 0x73.U -> 5.U, 0x0f.U -> 5.U)))

  def observeBus(bus: CoreBusPort, flush: Bool, s: BusStats, cycle: UInt): Unit = {
    val waiting = RegInit(false.B)
    val seen = RegInit(false.B)
    val start = Reg(UInt(64.W))
    val sample = bus.rsp.valid && !flush && Mux(waiting, !seen, bus.req.fire)
    val zero = !waiting && bus.req.fire && bus.rsp.valid
    count(s.response_count, sample)
    when(sample) { s.latency_cycle_sum := s.latency_cycle_sum + Mux(waiting, cycle - start, 0.U) }
    count(s.request_stall_cycle_count, bus.req.valid && !bus.req.ready)
    count(s.response_stall_cycle_count, bus.rsp.valid && !bus.rsp.ready)
    when(bus.req.fire) {
      start := cycle
      waiting := !zero || !bus.rsp.ready
      seen := zero && !flush && !bus.rsp.ready
    }.elsewhen(bus.rsp.fire || flush) { waiting := false.B; seen := false.B }
      .elsewhen(sample) { seen := true.B }
  }
}
