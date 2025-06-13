#include "Vtop.h"
#include "verilated.h"
#include "verilated_fst_c.h"
#include <assert.h>
#include <iostream>
#include <stdio.h>
#include <stdlib.h>

void single_cycle(Vtop *top, VerilatedFstC *tfp, VerilatedContext *contextp) {
  static int cnt = 0;
  top->clk = 0;
  contextp->timeInc(1);
  top->eval();
  tfp->dump(contextp->time());
  top->clk = 1;
  contextp->timeInc(1);
  top->eval();
  tfp->dump(contextp->time());
}

void reset(int n, Vtop *top, VerilatedFstC *tfp, VerilatedContext *contextp) {
  top->rst = 1;
  while (n-- > 0)
    single_cycle(top, tfp, contextp);
  top->rst = 0;
}
int main(int argc, char **argv) {
  VerilatedContext *contextp = new VerilatedContext;
  contextp->commandArgs(argc, argv);
  Vtop *top = new Vtop{contextp};
  VerilatedFstC *tfp = new VerilatedFstC;
  Verilated::traceEverOn(true);      // Trace enabled
  top->trace(tfp, 99);               // Trace signals
  tfp->open("./build/waveform.fst"); // Output FST file
  reset(10, top, tfp, contextp);
  int num;
  std::cout << "请输入一个正整数：";
  std::cin >> num;
  for (int i = 0; i < num; i++)
    single_cycle(top, tfp, contextp);
  tfp->close();
  delete top;
  delete contextp;
  return 0;
}
