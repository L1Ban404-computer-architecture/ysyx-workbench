#include "debug.h"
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

extern "C" void cpu_gpr_update(const svOpenArrayHandle regs_array) {
  int left = svLow(regs_array, 1);
  int right = svHigh(regs_array, 1);
  for (int i = left; i <= right; i++) {
    cpu.gpr[i] = *(uint32_t *)svGetArrElemPtr1(regs_array, i);
  }
}

extern "C" void cpu_csr_update(const svOpenArrayHandle regs_array) {
  int left = svLow(regs_array, 1);
  int right = svHigh(regs_array, 1);
  for (int i = left; i <= right; i++) {
    cpu.csr[i] = *(uint32_t *)svGetArrElemPtr1(regs_array, i);
  }
}