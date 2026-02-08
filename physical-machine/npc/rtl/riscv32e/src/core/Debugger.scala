package rtl.riscv32e.core

import chisel3._
import chisel3.util._

class Debugger extends Module {
  val io = IO(new Bundle {
    val pcVaild = Input(Bool())
    val pcBits = Input(new PCBus)
    val ifVaild = Input(Bool())
    val ifBits = Input(new IFBus)
    val idVaild = Input(Bool())
    val idBits = Input(new IDBus)
    val exVaild = Input(Bool())
    val exBits = Input(new EXBus)
    val lsVaild = Input(Bool())
    val lsBits = Input(new LSBus)
    val pcWVaild = Input(Bool())
    val pcWBits = Input(new PCBus)
    val gprWVaild = Input(Bool())
    val gprWBits = Input(new GprWriteBus)
  })

  val instBeginSync = Module(new InstBeginSyncBox)
  instBeginSync.io.pcVaild := io.pcVaild
  instBeginSync.io.pc := io.pcBits.pc

  val ifSync = Module(new IFSyncBox)
  ifSync.io.ifVaild := io.ifVaild
  ifSync.io.inst := io.ifBits.inst
  ifSync.io.resp := io.ifBits.resp

  val idSync = Module(new IDSyncBox)
  idSync.io.idVaild := io.idVaild
  idSync.io.invalidInst := io.idBits.conSignals.invalidInst

  val exSync = Module(new EXSyncBox)
  exSync.io.exVaild := io.exVaild
  exSync.io.memRen := io.exBits.conSignals.memRen
  exSync.io.rsize := io.exBits.conSignals.byteCon
  exSync.io.memWen := io.exBits.conSignals.memWen
  exSync.io.memAddr := io.exBits.aluResult

  val lsSync = Module(new LSSyncBox)
  lsSync.io.lsVaild := io.lsVaild
  lsSync.io.memRdata := io.lsBits.memRdata
  lsSync.io.memWdata := io.lsBits.memWdata
  lsSync.io.memWstrb := io.lsBits.memWstrb
  lsSync.io.resp := io.lsBits.resp

  val pcWriteSync = Module(new PCWriteSyncBox)
  pcWriteSync.io.pcvaild := io.pcWVaild
  pcWriteSync.io.pc := io.pcWBits.pc

  val gprWSync = Module(new GPRWriteSyncBox)
  gprWSync.io.gprWVaild := io.gprWVaild
  gprWSync.io.rd := io.gprWBits.rd
  gprWSync.io.data := io.gprWBits.data
}

class InstBeginSyncBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val pcVaild = Input(Bool())
    val pc = Input(UInt(32.W))
  })
  addResource("InstBeginSyncBox.v")
}

class IFSyncBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val ifVaild = Input(Bool())
    val inst = Input(UInt(32.W))
    val resp = Input(UInt(2.W))
  })
  addResource("IFSyncBox.v")
}

class IDSyncBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val idVaild = Input(Bool())
    val invalidInst = Input(Bool())
  })
  addResource("IDSyncBox.v")
}

class EXSyncBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val exVaild = Input(Bool())
    val memRen = Input(Bool())
    val rsize = Input(UInt(2.W))
    val memWen = Input(Bool())
    val memAddr = Input(UInt(32.W))
  })
  addResource("EXSyncBox.v")
}

class LSSyncBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val lsVaild = Input(Bool())
    val memRdata = Input(UInt(32.W))
    val memWdata = Input(UInt(32.W))
    val memWstrb = Input(UInt(4.W))
    val resp = Input(UInt(2.W))
  })
  addResource("LSSyncBox.v")
}

class PCWriteSyncBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val pcvaild = Input(Bool())
    val pc = Input(UInt(32.W))
  })
  addResource("PCWriteSyncBox.v")
}

class GPRWriteSyncBox extends BlackBox with HasBlackBoxResource {
  val io = IO(new Bundle {
    val gprWVaild = Input(Bool())
    val rd = Input(UInt(5.W))
    val data = Input(UInt(32.W))
  })
  addResource("GPRWriteSyncBox.v")
}
