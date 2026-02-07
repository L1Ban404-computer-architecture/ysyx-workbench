#include "common/debug.h"
#include <Vtop.h>
#include <cpu/decode.h>
#include <debugger.h>
#include <memory.h>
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

bool haltflag = false;
bool invflag = false;
bool updateflag = false;
DebugInfo debug_info;
uint32_t inst = 0;
uint64_t cycles = 0;
uint64_t instcnt = 0;

IFDEF(CONFIG_WAVE_OUTPUT, VerilatedFstC *tfp = nullptr);

static void invalid_inst(vaddr_t thispc) {
  error_log("invalid opcode(PC = " FMT_WORD "):\n", thispc);
  set_engine_state(ENGINE_ABORT, thispc, -1);
}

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
  haltflag = false;
  invflag = false;
  updateflag = false;
  debug_info = (DebugInfo){.cpu = &cpu, .s = s};
  s->pc = cpu.pc;
  s->isa.inst = paddr_read(CONFIG_MBASE, 4);

  // Execute cycles until an instruction is retired
  while (!updateflag && (MAX_CYCLES == 0 || cycles < MAX_CYCLES) &&
         is_running()) {
    cpu_exec_cycle();
  }
  // Update the CPU state
  updateflag = false;
  cpu_exec_cycle();

  s->snpc = s->pc + 4;
  s->dnpc = cpu.pc;

  if (haltflag) {
    set_engine_state(ENGINE_END, s->pc, cpu.gpr[10]);
  }
  if (invflag) {
    invalid_inst(s->pc);
  }
  if (MAX_CYCLES != 0 && cycles >= MAX_CYCLES) {
    printf("Time out after executing %ld cycles!\n", cycles);
    set_engine_state(ENGINE_ABORT, s->pc, cpu.gpr[10]);
  }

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
