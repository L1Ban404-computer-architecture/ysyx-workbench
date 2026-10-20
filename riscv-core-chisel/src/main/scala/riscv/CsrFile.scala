// SPDX-License-Identifier: Apache-2.0
package riscv

import chisel3._
import chisel3.util._

object CsrCommitOp extends ChiselEnum { val None, Write, Trap, Mret = Value }

class CsrState extends Bundle {
  val mstatus = UInt(32.W)
  val mtvec = UInt(32.W)
  val mepc = UInt(32.W)
  val mcause = UInt(32.W)
  val mtval = UInt(32.W)
}

class CsrCommit extends Bundle {
  val op = CsrCommitOp()
  val index = CsrIndex()
  val wdata = UInt(32.W)
  val trapEpc = UInt(32.W)
  val trapCause = UInt(4.W)
  val trapTval = UInt(32.W)
}

/** Machine-only CSR state. All changes occur at architectural commit. */
class CsrFile extends Module {
  val io = IO(new Bundle {
    val readIndex = Input(CsrIndex())
    val readData = Output(UInt(32.W))
    val commit = Input(new CsrCommit)
    val state = Output(new CsrState)
    val nextState = Output(new CsrState)
    val mtvec = Output(UInt(32.W))
    val mepc = Output(UInt(32.W))
  })

  val initial = WireDefault(0.U.asTypeOf(new CsrState))
  initial.mstatus := "h1800".U // Only M-mode exists, so MPP is always M.
  val state = RegInit(initial)
  val next = WireDefault(state)
  val c = io.commit

  switch(c.op) {
    is(CsrCommitOp.Trap) {
      next.mepc := c.trapEpc & "hfffffffc".U
      next.mcause := c.trapCause
      next.mtval := c.trapTval
      next.mstatus := "h1800".U | (state.mstatus(3).asUInt << 7)
    }
    is(CsrCommitOp.Mret) {
      next.mstatus := "h1880".U | (state.mstatus(7).asUInt << 3)
    }
    is(CsrCommitOp.Write) {
      switch(c.index) {
        is(CsrIndex.Mstatus) { next.mstatus := (c.wdata & "h88".U) | "h1800".U }
        is(CsrIndex.Mtvec) { next.mtvec := c.wdata & "hfffffffc".U }
        is(CsrIndex.Mepc) { next.mepc := c.wdata & "hfffffffc".U }
        is(CsrIndex.Mcause) { next.mcause := c.wdata }
        is(CsrIndex.Mtval) { next.mtval := c.wdata }
      }
    }
  }

  state := next
  io.readData := MuxLookup(io.readIndex, 0.U(32.W))(Seq(
    CsrIndex.Mvendorid -> "h79737978".U,
    CsrIndex.Marchid -> 25080230.U,
    CsrIndex.Mstatus -> state.mstatus,
    CsrIndex.Mtvec -> state.mtvec,
    CsrIndex.Mepc -> state.mepc,
    CsrIndex.Mcause -> state.mcause,
    CsrIndex.Mtval -> state.mtval
  ))
  io.state := state
  io.nextState := next
  io.mtvec := state.mtvec
  io.mepc := state.mepc
}
