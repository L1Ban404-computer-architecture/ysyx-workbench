package core

import chisel3._
import chisel3.experimental.ExtModule
import chisel3.util.HasExtModuleResource
import chisel3.util._

class Debugger extends Module {
  val io = IO(new Bundle {
    val pcVaild = Input(Bool())
    val pcReady = Input(Bool())
    val pcBits = Input(new PCBus)
    val ifVaild = Input(Bool())
    val ifReady = Input(Bool())
    val ifBits = Input(new IFBus)
    val idVaild = Input(Bool())
    val idReady = Input(Bool())
    val idBits = Input(new IDBus)
    val exVaild = Input(Bool())
    val exReady = Input(Bool())
    val exBits = Input(new EXBus)
    val lsVaild = Input(Bool())
    val lsReady = Input(Bool())
    val lsBits = Input(new LSBus)
    val pcWVaild = Input(Bool())
    val pcWReady = Input(Bool())
    val pcWBits = Input(new PCBus)
    val gprWVaild = Input(Bool())
    val gprWReady = Input(Bool())
    val gprWBits = Input(new GprWriteBus)
  })

  val instBeginSync = Module(new InstBeginSyncBox)
  instBeginSync.io.clock := clock
  instBeginSync.io.reset := reset
  instBeginSync.io.pcVaild := io.pcVaild
  instBeginSync.io.pcReady := io.pcReady
  instBeginSync.io.pc := io.pcBits.pc

  val ifSync = Module(new IFSyncBox)
  ifSync.io.clock := clock
  ifSync.io.reset := reset
  ifSync.io.ifVaild := io.ifVaild
  ifSync.io.ifReady := io.ifReady
  ifSync.io.inst := io.ifBits.inst
  ifSync.io.resp := io.ifBits.resp

  val idSync = Module(new IDSyncBox)
  idSync.io.clock := clock
  idSync.io.reset := reset
  idSync.io.idVaild := io.idVaild
  idSync.io.idReady := io.idReady
  idSync.io.invalidInst := io.idBits.conSignals.invalidInst

  val exSync = Module(new EXSyncBox)
  exSync.io.clock := clock
  exSync.io.reset := reset
  exSync.io.exVaild := io.exVaild
  exSync.io.exReady := io.exReady
  exSync.io.memRen := io.exBits.conSignals.memRen
  exSync.io.rsize := io.exBits.conSignals.byteCon
  exSync.io.memWen := io.exBits.conSignals.memWen
  exSync.io.memAddr := io.exBits.aluResult

  val lsSync = Module(new LSSyncBox)
  lsSync.io.clock := clock
  lsSync.io.reset := reset
  lsSync.io.lsVaild := io.lsVaild
  lsSync.io.lsReady := io.lsReady
  lsSync.io.memRdata := io.lsBits.memRdata
  lsSync.io.memWdata := io.lsBits.memWdata
  lsSync.io.memWstrb := io.lsBits.memWstrb
  lsSync.io.resp := io.lsBits.resp

  val pcWriteSync = Module(new PCWriteSyncBox)
  pcWriteSync.io.clock := clock
  pcWriteSync.io.reset := reset
  pcWriteSync.io.pcvaild := io.pcWVaild
  pcWriteSync.io.pcWReady := io.pcWReady
  pcWriteSync.io.pc := io.pcWBits.pc

  val gprWSync = Module(new GPRWriteSyncBox)
  gprWSync.io.clock := clock
  gprWSync.io.reset := reset
  gprWSync.io.gprWVaild := io.gprWVaild
  gprWSync.io.gprWReady := io.gprWReady
  gprWSync.io.rd := io.gprWBits.rd
  gprWSync.io.data := io.gprWBits.data
}

class InstBeginSyncBox extends ExtModule with HasExtModuleResource {
  val io = FlatIO(new Bundle {
    val clock = Input(Clock())
    val reset = Input(Bool())
    val pcVaild = Input(Bool())
    val pcReady = Input(Bool())
    val pc = Input(UInt(32.W))
  })
  addResource("InstBeginSyncBox.v")
}

class IFSyncBox extends ExtModule with HasExtModuleResource {
  val io = FlatIO(new Bundle {
    val clock = Input(Clock())
    val reset = Input(Bool())
    val ifVaild = Input(Bool())
    val ifReady = Input(Bool())
    val inst = Input(UInt(32.W))
    val resp = Input(UInt(2.W))
  })
  addResource("IFSyncBox.v")
}

class IDSyncBox extends ExtModule with HasExtModuleResource {
  val io = FlatIO(new Bundle {
    val clock = Input(Clock())
    val reset = Input(Bool())
    val idVaild = Input(Bool())
    val idReady = Input(Bool())
    val invalidInst = Input(Bool())
  })
  addResource("IDSyncBox.v")
}

class EXSyncBox extends ExtModule with HasExtModuleResource {
  val io = FlatIO(new Bundle {
    val clock = Input(Clock())
    val reset = Input(Bool())
    val exVaild = Input(Bool())
    val exReady = Input(Bool())
    val memRen = Input(Bool())
    val rsize = Input(UInt(2.W))
    val memWen = Input(Bool())
    val memAddr = Input(UInt(32.W))
  })
  addResource("EXSyncBox.v")
}

class LSSyncBox extends ExtModule with HasExtModuleResource {
  val io = FlatIO(new Bundle {
    val clock = Input(Clock())
    val reset = Input(Bool())
    val lsVaild = Input(Bool())
    val lsReady = Input(Bool())
    val memRdata = Input(UInt(32.W))
    val memWdata = Input(UInt(32.W))
    val memWstrb = Input(UInt(4.W))
    val resp = Input(UInt(2.W))
  })
  addResource("LSSyncBox.v")
}

class PCWriteSyncBox extends ExtModule with HasExtModuleResource {
  val io = FlatIO(new Bundle {
    val clock = Input(Clock())
    val reset = Input(Bool())
    val pcvaild = Input(Bool())
    val pcWReady = Input(Bool())
    val pc = Input(UInt(32.W))
  })
  addResource("PCWriteSyncBox.v")
}

class GPRWriteSyncBox extends ExtModule with HasExtModuleResource {
  val io = FlatIO(new Bundle {
    val clock = Input(Clock())
    val reset = Input(Bool())
    val gprWVaild = Input(Bool())
    val gprWReady = Input(Bool())
    val rd = Input(UInt(5.W))
    val data = Input(UInt(32.W))
  })
  addResource("GPRWriteSyncBox.v")
}

class CsrUpdateBox extends ExtModule(Map("NUM_REGS" -> CSRs.NR_CSR.id)) with HasExtModuleResource {
  val io = FlatIO(new Bundle {
    val regs = Input(UInt((CSRs.NR_CSR.id * 32).W))
  })
  addResource("CsrUpdateBox.v")
}
