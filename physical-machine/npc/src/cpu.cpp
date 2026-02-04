#include <Vtop.h>
#include <cpu/decode.h>
#include <debugger.h>
#include <memory.h>
IFDEF(CONFIG_DEVICE, #include<nvboard.h>)
#include <platform.h>
#include <verilated.h>
#include <verilated_fst_c.h>

#define MAX_CYCLES 0 // 0 means no limit

extern CPU_state cpu;
bool haltflag = false;
bool invflag = false;
bool updateflag = false;
uint64_t cycles = 0;
DebugInfo debug_info;

uint32_t inst = 0;
VerilatedContext *contextp = nullptr;
Vtop *top = nullptr;
IFDEF(CONFIG_WAVE_OUTPUT, VerilatedFstC *tfp = nullptr);

static void invalid_inst(vaddr_t thispc) {
  uint32_t temp[2];
  vaddr_t pc = thispc;
  temp[0] = paddr_read(pc, 4);
  temp[1] = paddr_read(pc + 4, 4);

  uint8_t *p = (uint8_t *)temp;
  printf("invalid opcode(PC = " FMT_WORD "):\n"
         "\t%02x %02x %02x %02x %02x %02x %02x %02x ...\n"
         "\t%08x %08x...\n",
         thispc, p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7], temp[0],
         temp[1]);
  printf("There are two cases which will trigger this unexpected exception:\n"
         "1. The instruction at PC = " FMT_WORD " is not implemented.\n"
         "2. Something is implemented incorrectly.\n",
         thispc);
  printf("Find this PC(" FMT_WORD
         ") in the disassembling result to distinguish which case it is.\n\n",
         thispc);
  printf(ANSI_FMT("If it is the first case, see\n%s\nfor more details.\n\n"
                  "If it is the second case, remember:\n"
                  "* The machine is always right!\n"
                  "* Every line of untested code is always wrong!\n\n",
                  ANSI_FG_RED),
         isa_logo);

  set_engine_state(ENGINE_ABORT, thispc, -1);
}

static void cpu_exec_cycle() {
  top->clock = 0;
  top->eval();
  IFDEF(CONFIG_DEVICE, nvboard_update(););
  contextp->timeInc(5);
  IFDEF(CONFIG_WAVE_OUTPUT, tfp->dump(contextp->time()););
  top->clock = 1;
  top->eval();
  IFDEF(CONFIG_DEVICE, nvboard_update(););
  contextp->timeInc(5);
  IFDEF(CONFIG_WAVE_OUTPUT, tfp->dump(contextp->time()););
  cycles++;
}

extern "C" void cpu_exec_once(Decode *s) {
  haltflag = false;
  invflag = false;
  updateflag = false;
  debug_info = (DebugInfo){.cpu = &cpu, .s = s};
  s->pc = cpu.pc;
  s->isa.inst = paddr_read(cpu.pc, 4);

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
  return;
}
void nvboard_bind_all_pins(Vtop *top);
void set_divisor(uint16_t d);
// engine-API
extern "C" void init_cpu(const char *wave_file) {
  contextp = new VerilatedContext;
  top = new Vtop{contextp};
  IFDEF(CONFIG_WAVE_OUTPUT, tfp = new VerilatedFstC;);
  IFDEF(CONFIG_WAVE_OUTPUT, Verilated::traceEverOn(true););
  IFDEF(CONFIG_WAVE_OUTPUT, top->trace(tfp, 99););
  IFDEF(CONFIG_WAVE_OUTPUT, tfp->open(wave_file););
  IFDEF(CONFIG_DEVICE, nvboard_bind_all_pins(top););
  IFDEF(CONFIG_DEVICE, nvboard_init(););
  IFDEF(CONFIG_DEVICE, set_divisor(1););
  top->reset = 1;
  for (int i = 0; i < 10; i++)
    cpu_exec_cycle();
  top->reset = 0;
}
extern "C" void close_cpu() {
  IFDEF(CONFIG_WAVE_OUTPUT, tfp->close(););
  delete top;
  delete contextp;
  IFDEF(CONFIG_WAVE_OUTPUT, delete tfp;);
  IFDEF(CONFIG_DEVICE, nvboard_quit(););
  Log("cpu time spent = %ld cycles", cycles);
}
