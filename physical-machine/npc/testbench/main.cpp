#include "main.h"
#include "Vtop.h"
#include "verilated.h"
#include "verilated_fst_c.h"
#include <cstdint>
#include <iostream>
#include <sys/types.h>
VerilatedContext *contextp = nullptr;
Vtop *top = nullptr;
VerilatedFstC *tfp = nullptr;
int cycle = 0;
bool haltflag = false;
bool invflag = false;
int ret_data = 0;
unsigned int npc = 0;
unsigned int pc0 = 0;
unsigned int reg[32];
void init_memory(const char *file);
void dump_memory(const char *file);

extern "C" void invalid() { invflag = true; };
extern "C" void cpu_pc_update(int pc) {
  pc0 = npc;
  npc = (uint32_t)pc;
}
extern "C" void cpu_gpr_update(int r0, int r1, int r2, int r3, int r4, int r5,
                               int r6, int r7, int r8, int r9, int r10, int r11,
                               int r12, int r13, int r14, int r15, int r16,
                               int r17, int r18, int r19, int r20, int r21,
                               int r22, int r23, int r24, int r25, int r26,
                               int r27, int r28, int r29, int r30, int r31) {
#define SET_REG(i) reg[i] = r##i;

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
extern "C" void halt() { haltflag = 1; }

static void update(int n = 1) {
  do {
    top->clock = 0;
    top->eval();
    contextp->timeInc(5);
    tfp->dump(contextp->time());
    top->clock = 1;
    top->eval();
    contextp->timeInc(5);
    tfp->dump(contextp->time());
    cycle++;
  } while ((!haltflag) & (!invflag) & (cycle < n) & (n > 0));
}

int main(int argc, char **argv) {
  if (argc < 2) {
    std::cout << "No assembly code provided." << std::endl;
  }
  contextp = new VerilatedContext;
  contextp->commandArgs(argc, argv);
  top = new Vtop{contextp};
  tfp = new VerilatedFstC;
  Verilated::traceEverOn(true);      // Trace enabled
  top->trace(tfp, 99);               // Trace signals
  tfp->open("./build/waveform.fst"); // Output FST file
  init_memory(argv[1]);
  dump_memory("./build/image_old.txt");
  top->reset = 1;
  update();
  top->reset = 0;
  cycle = 0;
  update(MAX_CYCLES);
  if (haltflag) {
    ret_data = reg[10];
    if (ret_data == 0)
      printf(ANSI_FMT("HIT GOOD TRAP: ", ANSI_FG_GREEN));
    else
      printf(ANSI_FMT("HIT BAD TRAP: ", ANSI_FG_RED));
    printf("Halt after executing %d cycles! pc: 0x%08x\n", cycle, pc0);
  }
  if (cycle > MAX_CYCLES && MAX_CYCLES > 0) {
    printf(ANSI_FMT("HIT BAD TRAP: ", ANSI_FG_RED));
    printf("Time out after executing %d cycles! pc: 0x%08x\n", cycle, pc0);
    ret_data = -1;
  }
  if (invflag) {
    printf(ANSI_FMT("INSTRUCTION INVALID! pc: 0x%08x\n", ANSI_FG_RED), pc0);
    ret_data = -1;
  }
  update();
  tfp->close();
  dump_memory("./build/image_new.txt");
  return ret_data;
}
