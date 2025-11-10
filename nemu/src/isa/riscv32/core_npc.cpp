#include "utils.h"
#include <Vtop.h>
#include <cpu/cpu.h>
#include <cpu/decode.h>
#include <cstdint>
#include <isa.h>
#include <memory/vaddr.h>
#include <sys/types.h>
#include <verilated.h>
#include <verilated_fst_c.h>
#define MAX_CYCLES -1

bool haltflag = false;
bool invflag = false;

bool ret_flag = false;
bool call_flag = false;
bool exc_flag = false;
bool mret_flag = false;

uint32_t inst = 0;
VerilatedContext *contextp = nullptr;
Vtop *top = nullptr;
VerilatedFstC *tfp = nullptr;

extern "C" int isa_exec_once(Decode *s) {
  static int cycles = 0;

  s->snpc = s->pc + 4;

  top->clock = 0;
  top->eval();
  contextp->timeInc(5);
  tfp->dump(contextp->time());

  s->isa.inst = inst;

  top->clock = 1;
  top->eval();
  contextp->timeInc(5);
  tfp->dump(contextp->time());
  cycles++;

  s->dnpc = cpu.pc;

  if (haltflag) {
    NEMUTRAP(s->pc, cpu.gpr[10]);
  }
  if (invflag) {
    INV(s->pc);
  }
  if (MAX_CYCLES > 0 && cycles >= MAX_CYCLES) {
    printf("Time out after executing %d cycles!\n", cycles);
    set_nemu_state(NEMU_ABORT, s->pc, cpu.gpr[10]);
  }

  return 0;
}

extern "C" void close_npc() {
  isa_exec_once(new Decode);
  tfp->close();
  delete top;
  delete contextp;
}

// DPI-C
extern "C" void invalid() { invflag = true; };
extern "C" void halt() { haltflag = true; }
extern "C" void cpu_pc_update(int pc) { cpu.pc = pc; }
extern "C" int mem_read(int raddr) { return vaddr_read(raddr & ~0x3, 4); }
extern "C" int inst_read(int raddr) {
  inst = vaddr_ifetch(raddr, 4);
  return inst;
}
extern "C" void mem_write(int waddr, int wdata, char bytenum) {
  vaddr_write(waddr, bytenum, wdata);
}
extern "C" void cpu_gpr_update(int r0, int r1, int r2, int r3, int r4, int r5,
                               int r6, int r7, int r8, int r9, int r10, int r11,
                               int r12, int r13, int r14, int r15, int r16,
                               int r17, int r18, int r19, int r20, int r21,
                               int r22, int r23, int r24, int r25, int r26,
                               int r27, int r28, int r29, int r30, int r31) {
#define SET_REG(i) cpu.gpr[i] = r##i;
  SET_REG(0)
  SET_REG(1)
  SET_REG(2)
  SET_REG(3)
  SET_REG(4)
  SET_REG(5)
  SET_REG(6)
  SET_REG(7)
  SET_REG(8)
  SET_REG(9)
  SET_REG(10)
  SET_REG(11)
  SET_REG(12)
  SET_REG(13)
  SET_REG(14)
  SET_REG(15)
  SET_REG(16)
  SET_REG(17)
  SET_REG(18)
  SET_REG(19)
  SET_REG(20)
  SET_REG(21)
  SET_REG(22)
  SET_REG(23)
  SET_REG(24)
  SET_REG(25)
  SET_REG(26)
  SET_REG(27)
  SET_REG(28)
  SET_REG(29)
  SET_REG(30)
  SET_REG(31)
#undef SET_REG
}

extern "C" void cpu_csr_update(int mcycle, int mcycleh, int mcause, int mtvec,
                               int mepc, int mvendorid, int marchid) {};