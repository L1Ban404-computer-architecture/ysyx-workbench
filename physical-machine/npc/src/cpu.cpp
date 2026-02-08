#include "common/debug.h"
#include <Vtop.h>
#include <cpu/decode.h>
#include <debugger.h>
#include <memory.h>
#include <pip-stage.h>
#ifdef CONFIG_DEVICE
#include <nvboard.h>
#endif
#include <platform.h>
#include <verilated.h>
#include <verilated_fst_c.h>

#define MAX_CYCLES 0 // 0 means no limit

extern CPU_state cpu;
extern VerilatedContext *contextp;
extern Vtop *top;

DebugInfo debug_info;
uint64_t cycles = 0;
uint64_t instcnt = 0;

IFDEF(CONFIG_WAVE_OUTPUT, VerilatedFstC *tfp = nullptr);

static void cpu_exec_cycle() {
  top->clock = 0;
  top->eval();
  contextp->timeInc(5);
  IFDEF(CONFIG_WAVE_OUTPUT, tfp->dump(contextp->time()););
  top->clock = 1;
  top->eval();
  contextp->timeInc(5);
  IFDEF(CONFIG_WAVE_OUTPUT, tfp->dump(contextp->time()););
  IFDEF(CONFIG_DEVICE, nvboard_update(););
  cycles++;
}

extern "C" void cpu_exec_once(Decode *s) {
  pip_stages.endflag = false;
  debug_info = (DebugInfo){.cpu = &cpu, .s = s};

  // Execute cycles until an instruction is retired
  while (!pip_stages.endflag && (MAX_CYCLES == 0 || cycles < MAX_CYCLES) &&
         is_running()) {
    cpu_exec_cycle();
  }
  // Update the CPU state
  cpu_exec_cycle();

  s->pc = pip_stages.pc;
  s->snpc = s->pc + 4;
  s->dnpc = cpu.pc;
  s->isa.inst = pip_stages.inst;

  Assert(MAX_CYCLES == 0 || cycles < MAX_CYCLES,
         "Time out after executing %ld cycles!\n", cycles);

#define INSTPAT_INST(s) ((s)->isa.inst)
#define INSTPAT_MATCH(s, name, ...)                                            \
  {                                                                            \
    __VA_ARGS__;                                                               \
  }
  INSTPAT_START();
#ifdef CONFIG_FTRACE
  INSTPAT("??????? ????? ????? 000 00001 11001 11", JALR,
          debug_info.call_flag = true;);
  INSTPAT("??????? ????? ????? ??? 00001 11011 11", JAL,
          debug_info.call_flag = true;);
  INSTPAT("0000000 00000 00001 000 00000 11001 11", RET,
          debug_info.ret_flag = true;);
#endif
#ifdef CONFIG_ETRACE
  INSTPAT("0000000 00000 00000 000 00000 11100 11", ecall,
          debug_info.exc_flag = true;);
  INSTPAT("0011000 00010 00000 000 00000 11100 11", mret,
          debug_info.mret_flag = true;);
#endif
  INSTPAT_END();
  instcnt++;
  return;
}
void nvboard_bind_all_pins(Vtop *top);
// engine-API
extern "C" void init_cpu(const char *wave_file) {
  IFDEF(CONFIG_WAVE_OUTPUT, tfp = new VerilatedFstC;);
  IFDEF(CONFIG_WAVE_OUTPUT, Verilated::traceEverOn(true););
  IFDEF(CONFIG_WAVE_OUTPUT, top->trace(tfp, 99););
  IFDEF(CONFIG_WAVE_OUTPUT, tfp->open(wave_file););
  IFDEF(CONFIG_DEVICE, nvboard_bind_all_pins(top););
  IFDEF(CONFIG_DEVICE, nvboard_init(););
  top->reset = 1;
  for (int i = 0; i < 11; i++)
    cpu_exec_cycle();
  top->reset = 0;
}
extern "C" void close_cpu() {
  IFDEF(CONFIG_WAVE_OUTPUT, tfp->close(););
  delete top;
  delete contextp;
  IFDEF(CONFIG_WAVE_OUTPUT, delete tfp;);
  IFDEF(CONFIG_DEVICE, nvboard_quit(););
  Log("cpu time spent = %ld cycles, %ld instructions.", cycles, instcnt);
  Log("The IPC = %f", (double)instcnt / cycles);
}
