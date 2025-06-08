#include "Vtop.h"
#include "verilated.h"
#include "verilated_fst_c.h"
#include <assert.h>
#include <iostream>
#include <stdio.h>
#include <stdlib.h>

void single_cycle(Vtop *top, VerilatedFstC *tfp) {
  static int cnt = 0;
  top->clk = 0;
  top->eval();
  cnt++;
  tfp->dump(cnt);
  top->clk = 1;
  top->eval();
  cnt++;
  tfp->dump(cnt);
}

void reset(int n, Vtop *top, VerilatedFstC *tfp) {
  top->rst = 1;
  while (n-- > 0)
    single_cycle(top, tfp);
  top->rst = 0;
}
int main(int argc, char **argv) {
  VerilatedContext *contextp = new VerilatedContext;
  contextp->commandArgs(argc, argv);
  Vtop *top = new Vtop{contextp};
  VerilatedFstC *tfp = new VerilatedFstC;
  Verilated::traceEverOn(true); // Trace enabled
  top->trace(tfp, 99);          // Trace signals
  tfp->open("waveform.fst");    // Output FST file
  reset(10, top, tfp);
  int num;
  std::cout << "请输入一个正整数：";
  std::cin >> num;
  for (int i = 0; i < num; i++)
    single_cycle(top, tfp);
  tfp->close();
  delete top;
  delete contextp;
  return 0;
}
