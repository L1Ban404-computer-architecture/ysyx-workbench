#include "Vtop.h"
#include "verilated.h"
#include "verilated_fst_c.h"
#include <assert.h>
#include <iostream>
#include <stdlib.h>

void init_memory(const char *file);
void update_memory();
void dump_memory(const char *file);

VerilatedContext *contextp = nullptr;
Vtop *top = nullptr;
VerilatedFstC *tfp = nullptr;

static void single_cycle() {
  static int cnt = 0;
  top->clock = 0;
  contextp->timeInc(1);
  top->eval();
  tfp->dump(contextp->time());
  top->clock = 1;
  contextp->timeInc(1);
  top->eval();
  tfp->dump(contextp->time());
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
  single_cycle();
  top->reset = 0;
  single_cycle();
  int cycle = 0;
  while (1) {
    update_memory();
    single_cycle();
    if (top->io_halt_cpp) {
      printf("Halt at cycle %d\n", cycle);
      break;
    }
    if (cycle++ >= 5) {
      printf("Time out before cycle %d\n", cycle);
      break;
    }
  }
  tfp->close();
  dump_memory("./build/image_new.txt");
}