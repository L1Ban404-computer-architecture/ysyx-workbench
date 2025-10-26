#include "cpu/cpu.h"
#include "Vtop.h"
#include "cpu/decode.h"
#include "isa.h"
#include "memory/paddr.h"
#include "utils.h"
#include "verilated.h"
#include "verilated_fst_c.h"
#include <sys/types.h>
#define MAX_CYCLES 1000000

bool haltflag = false;
bool invflag = false;
VerilatedContext *contextp = nullptr;
Vtop *top = nullptr;
VerilatedFstC *tfp = nullptr;

extern "C" int npc_exec_once(Decode *s) {
  static int cycles = 0;

  s->pc = cpu.pc;
  top->clock = 0;
  top->eval();
  contextp->timeInc(5);
  tfp->dump(contextp->time());
  top->clock = 1;
  top->eval();
  contextp->timeInc(5);
  tfp->dump(contextp->time());
  cycles++;
  s->dnpc = cpu.pc;

  if (haltflag)
    NEMUTRAP(s->pc, cpu.gpr[10]);
  if (invflag)
    INV(s->pc);
  if (MAX_CYCLES > 0 && cycles >= MAX_CYCLES) {
    printf("Time out after executing %d cycles!\n", cycle);
    NEMUTRAP(s->pc, cpu.gpr[10]);
  }
  tfp->close();
  return 0;
}

static void init_memory() {
  const uint32_t img[] = {
      0x00000297, // auipc t0,0
      0x00028823, // sb  zero,16(t0)
      0x0102c503, // lbu a0,16(t0)
      0x00100073, // ebreak (used as nemu_trap)
      0xdeadbeef, // some data
  };
  memcpy(guest_to_host(RESET_VECTOR), img, sizeof(img));
}

static void restart() {
  top->reset = 1;
  npc_exec_once(new Decode());
  top->reset = 0;
}

extern "C" void init_npc() {
  contextp = new VerilatedContext;
  top = new Vtop{contextp};
  tfp = new VerilatedFstC;
  Verilated::traceEverOn(true);      // Trace enabled
  top->trace(tfp, 99);               // Trace signals
  tfp->open("./build/waveform.fst"); // Output FST file
  init_memory();
}

// DPI-C
extern "C" void invalid() { invflag = true; };
extern "C" void halt() { haltflag = true; }
extern "C" void cpu_pc_update(int pc) { cpu.pc = pc; }
extern "C" void cpu_gpr_update(int regs[32]) {
  for (int i = 0; i < 32; i++) {
    cpu.gpr[i] = regs[i];
  }
}
