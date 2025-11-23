/***************************************************************************************
 * Copyright (c) 2014-2024 Zihao Yu, Nanjing University
 *
 * NEMU is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan
 * PSL v2. You may obtain a copy of Mulan PSL v2 at:
 *          http://license.coscl.org.cn/MulanPSL2
 *
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY
 * KIND, EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO
 * NON-INFRINGEMENT, MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 *
 * See the Mulan PSL v2 for more details.
 ***************************************************************************************/
#include <Vtop.h>
#include <cpu/decode.h>
#include <isa.h>
#include <memory/paddr.h>
#include <verilated.h>
#include <verilated_fst_c.h>

extern VerilatedContext *contextp;
extern Vtop *top;
extern VerilatedFstC *tfp;

void cpu_exec_once(Decode *s);

static void init_memory() {
  const uint32_t img[] = {
      0x00000297, // auipc t0,0
      0x00028823, // sb  zero,16(t0)
      0x0102c503, // lbu a0,16(t0)
      0x00100073, // ebreak (used as nemu_trap)
      0xdeadbeef, // some data
  };
  memcpy(guest_to_host(RESET_VECTOR), img, sizeof(img));
}

static void restart() {
  top->reset = 1;
  cpu_exec_once(new Decode());
  top->reset = 0;
}

extern "C" void init_cpu(const char *wave_file) {
  contextp = new VerilatedContext;
  top = new Vtop{contextp};
  tfp = new VerilatedFstC;
  Verilated::traceEverOn(true); // Trace enabled
  top->trace(tfp, 99);          // Trace signals
  tfp->open(wave_file);         // Output FST file
  init_memory();
  restart();
}

extern "C" void close_cpu() {
  cpu_exec_once(new Decode);
  tfp->close();
  delete top;
  delete contextp;
}