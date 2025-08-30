#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <iostream>

#include "Vtop.h"
#include "nvboard.h"
#include "verilated.h"
#include "verilated_fst_c.h"

VerilatedContext *contextp = nullptr;
TOP_NAME *top = nullptr;
VerilatedFstC *tfp = nullptr;

void nvboard_bind_all_pins(TOP_NAME *top);

static void single_cycle() {
  static int cnt = 0;
  top->clk = 0;
  contextp->timeInc(1);
  top->eval();
  tfp->dump(contextp->time());
  usleep(1000);
  top->clk = 1;
  contextp->timeInc(1);
  top->eval();
  tfp->dump(contextp->time());
  usleep(1000);
}

int main(int argc, char **argv) {
  contextp = new VerilatedContext;
  contextp->commandArgs(argc, argv);
  top = new Vtop{contextp};
  tfp = new VerilatedFstC;
  Verilated::traceEverOn(true);       // Trace enabled
  top->trace(tfp, 99);                // Trace signals
  tfp->open("./build/waveform.fst");  // Output FST file
  nvboard_bind_all_pins(top);
  nvboard_init();

  while (1) {
    nvboard_update();
    single_cycle();
  }
}
