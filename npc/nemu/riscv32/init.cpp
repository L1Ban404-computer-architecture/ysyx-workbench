#include "Vtop.h"
#include "cpu/decode.h"
#include "memory/paddr.h"
#include "verilated.h"
#include "verilated_fst_c.h"

int npc_exec_once(Decode *s);

VerilatedContext *contextp = nullptr;
Vtop *top = nullptr;
VerilatedFstC *tfp = nullptr;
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
  npc_exec_once(NULL);
  top->reset = 0;
}
void init_npc() {
  contextp = new VerilatedContext;
  top = new Vtop{contextp};
  tfp = new VerilatedFstC;
  Verilated::traceEverOn(true);      // Trace enabled
  top->trace(tfp, 99);               // Trace signals
  tfp->open("./build/waveform.fst"); // Output FST file
  init_memory();
}
