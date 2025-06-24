#include "Vtop.h"
#include "nvboard.h"
#include "verilated.h"
#include "verilated_fst_c.h"
#include <assert.h>
#include <iostream>
#include <stdio.h>
#include <stdlib.h>
#include <chrono>
#include <thread>

VerilatedContext *contextp = nullptr;
TOP_NAME *top = nullptr;
VerilatedFstC *tfp = nullptr;

void nvboard_bind_all_pins(TOP_NAME *top);

static void single_cycle()
{
  top->clk = 0;
  contextp->timeInc(1);
  top->eval();
  tfp->dump(contextp->time());
  top->clk = 1;
  contextp->timeInc(1);
  top->eval();
  tfp->dump(contextp->time());
}

int main(int argc, char **argv)
{
  contextp = new VerilatedContext;
  contextp->commandArgs(argc, argv);
  top = new Vtop{contextp};
  tfp = new VerilatedFstC;
  Verilated::traceEverOn(true);      // Trace enabled
  top->trace(tfp, 99);               // Trace signals
  tfp->open("./build/waveform.fst"); // Output FST file
  nvboard_bind_all_pins(top);
  nvboard_init();

  using namespace std::chrono;
  auto last_exec = steady_clock::now();
  while (true)
  {
    // 代码块1：每次循环都执行
    nvboard_update();

    // 检查是否已经过了1秒
    auto now = steady_clock::now();
    if (duration_cast<seconds>(now - last_exec).count() >= 1)
    {
      // 代码块2：每秒执行一次
      single_cycle();
      last_exec = now;
    }

    // while (1)
    // {
    //   nvboard_update();
    //   single_cycle();
    // }
  }
}
