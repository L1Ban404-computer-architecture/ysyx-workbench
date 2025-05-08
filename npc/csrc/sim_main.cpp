#include "Vtop.h"
#include "verilated.h"
#include "verilated_fst_c.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
  VerilatedContext *contextp = new VerilatedContext;
  contextp->commandArgs(argc, argv);
  Vtop *top = new Vtop{contextp};
  VerilatedFstC *tfp = new VerilatedFstC;
  Verilated::traceEverOn(true); // Trace enabled
  top->trace(tfp, 99);          // Trace signals
  tfp->open("waveform.fst");    // Output FST file
  int t = 0;
  for (int i = 1; i < 10; i++) {
    int input_a = rand() & 1;
    int input_b = rand() & 1;
    top->a = input_a;
    top->b = input_b;
    top->eval();
    tfp->dump(t);
    printf("a = %d, b = %d, f = %d\n", input_a, input_b, top->f);
    assert(top->f == (input_a ^ input_b));
    t = t + 10;
  }
  tfp->close();
  delete top;
  delete contextp;
  return 0;
}
