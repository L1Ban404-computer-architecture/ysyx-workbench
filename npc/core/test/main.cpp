#include "Vtop.h"
#include "verilated.h"
#include "verilated_fst_c.h"
#include <assert.h>
#include <iostream>
#include <stdlib.h>

void init_memory(const char *file);
void dump_memory(const char *file);
void read_memory();
void write_memory();

VerilatedContext *contextp = nullptr;
Vtop *top = nullptr;
VerilatedFstC *tfp = nullptr;
static void res_update(int i) {
  top->eval();
  read_memory();
  for (; i > 0; i--) {
    top->eval();
    contextp->timeInc(1);
    tfp->dump(contextp->time());
  }
}
static void single_cycle() {
  top->clock = 0;
  res_update(5);
  write_memory();
  top->clock = 1;
  res_update(5);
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
  int cycle = 0;
  while (!Verilated::gotFinish() || cycle < 100) {
    single_cycle();
    cycle++;
    // if (top->io_halt_cpp) {
    //   printf("Halt after executing %d insts\n", cycle);
    //   break;
    // }
    // if (cycle >= 100) {
    //   printf("Time out after executing %d insts\n", cycle);
    //   break;
    // }
  }
  if (Verilated::gotFinish())
    printf("Halt after executing %d insts\n", cycle);
  else
    printf("Time out after executing %d insts\n", cycle);

  tfp->close();
  dump_memory("./build/image_new.txt");
}