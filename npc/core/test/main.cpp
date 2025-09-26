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

static void single_cycle() {
  ////////////////
  read_memory();
  top->eval();
  read_memory();
  top->eval();
  /////////////////
  top->clock = 0;
  ////////////////
  read_memory();
  top->eval();
  read_memory();
  top->eval();
  /////////////////
  contextp->timeInc(5);
  tfp->dump(contextp->time());
  ////////////////
  read_memory();
  top->eval();
  read_memory();
  top->eval();
  /////////////////
  top->clock = 1;
  top->eval();    // update pc
  read_memory();  // get instruction
  top->eval();    // get address
  read_memory();  // get data
  top->eval();    // Final status
  write_memory(); // write data
  ///////////////////
  read_memory();
  top->eval();
  read_memory();
  top->eval();
  //////////////////
  contextp->timeInc(5);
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
  int cycle = 0;
  while (!Verilated::gotFinish() && cycle < 20) {
    single_cycle();
    cycle++;
  }
  if (Verilated::gotFinish())
    printf("Halt after executing %d insts\n", cycle);
  else
    printf("Time out after executing %d insts\n", cycle);

  tfp->close();
  dump_memory("./build/image_new.txt");
}