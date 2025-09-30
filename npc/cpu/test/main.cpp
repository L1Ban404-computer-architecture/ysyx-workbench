#include "main.h"
#include "Vtop.h"
#include "verilated.h"
#include "verilated_fst_c.h"
#include <iostream>
VerilatedContext *contextp = nullptr;
Vtop *top = nullptr;
VerilatedFstC *tfp = nullptr;
int cycle = 0;
bool haltflag = false;
int ret_data = 0;
void init_memory(const char *file);
void dump_memory(const char *file);

static void update(int n = 1) {
  for (; (cycle < n) & (!haltflag); cycle++) {
    top->clock = 0;
    top->eval();
    contextp->timeInc(5);
    tfp->dump(contextp->time());
    top->clock = 1;
    top->eval();
    contextp->timeInc(5);
    tfp->dump(contextp->time());
  }
}

extern "C" void halt(int ret) {
  haltflag = 1;
  ret_data = ret;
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
  top->clock = 0;
  top->eval();
  contextp->timeInc(5);
  if (haltflag) {
    if (ret_data == 0)
      printf(ANSI_FMT("HIT GOOD TRAP: ", ANSI_FG_GREEN));
    else
      printf(ANSI_FMT("HIT BAD TRAP: ", ANSI_FG_RED));
    printf("Halt after executing %d cycles!\n", cycle);
  } else {
    printf(ANSI_FMT("HIT BAD TRAP: ", ANSI_FG_RED));
    printf("Time out after executing %d cycles!\n", cycle);
    ret_data = -1;
  }
  tfp->close();
  dump_memory("./build/image_new.txt");
  return ret_data;
}
