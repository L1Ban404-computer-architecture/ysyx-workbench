#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include <iostream>

#include "Vtop.h"
#include "verilated.h"
#include "verilated_fst_c.h"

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
  contextp = new VerilatedContext;
  contextp->commandArgs(argc, argv);
  top = new Vtop{contextp};
  tfp = new VerilatedFstC;
  Verilated::traceEverOn(true);       // Trace enabled
  top->trace(tfp, 99);                // Trace signals
  tfp->open("./build/waveform.fst");  // Output FST file
  top->reset = 1;
  single_cycle();
  top->reset = 0;
  single_cycle();
  while (1) {
    single_cycle();
  }
}