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
uint64_t type_cnts[6] = {0};
uint64_t type_stage_cycles[6][5] = {{0}};

PipStage *pip = nullptr;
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
  // Clear all pip members (preserve log_file_)
  pip->ifcost = 0;
  pip->lscost = 0;
  pip->idcost = 0;
  pip->excost = 0;
  pip->wbcost = 0;
  pip->inst_type = PipStage::InstType::Other;
  pip->endflag = false;

  debug_info = (DebugInfo){.cpu = &cpu, .s = s};

  // Execute cycles until an instruction is retired
  while (!pip->endflag && (MAX_CYCLES == 0 || cycles < MAX_CYCLES) &&
         is_running()) {
    cpu_exec_cycle();
  }
  IFDEF(CONFIG_YSYXSOC, if (pip->pc > 0xa0000000))
  pip->updatecnt();
#ifdef CONFIG_PIPSTAGE_OUTPUT
  pip->updateLog();
#endif
  // Update the CPU state
  // cpu_exec_cycle();

  s->pc = pip->pc;
  s->snpc = s->pc + 4;
  s->dnpc = cpu.pc;
  s->isa.inst = pip->inst;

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

// engine-API
void nvboard_bind_all_pins(Vtop *top);
extern "C" void init_cpu(const char *build_path) {
#ifdef CONFIG_WAVE_OUTPUT
  tfp = new VerilatedFstC;
  Verilated::traceEverOn(true);
  top->trace(tfp, 99);
  char wave_file[256];
  snprintf(wave_file, sizeof(wave_file), "%s/NPC-wave.fst", build_path);
  tfp->open(wave_file);
#endif
#ifdef CONFIG_DEVICE
  nvboard_bind_all_pins(top);
  nvboard_init();
#endif
  pip = new PipStage();
#ifdef CONFIG_PIPSTAGE_OUTPUT
  char pip_file[256];
  snprintf(pip_file, sizeof(pip_file), "%s/NPC-pip-stage.log", build_path);
  pip->openLog(pip_file);
#endif
  cpu.pc = RESET_VECTOR;
  top->reset = 1;
  for (int i = 0; i < 11; i++)
    cpu_exec_cycle();
  top->reset = 0;
}
extern "C" void close_cpu() {
  IFDEF(CONFIG_WAVE_OUTPUT, tfp->close(););
#ifdef CONFIG_PIPSTAGE_OUTPUT
  pip->closeLog();
#endif
  delete pip;
  delete top;
  delete contextp;
  IFDEF(CONFIG_WAVE_OUTPUT, delete tfp;);
  IFDEF(CONFIG_DEVICE, nvboard_quit(););
  Log("cpu time spent = %ld cycles, %ld instructions.", cycles, instcnt);
  Log("The IPC = %f", (double)instcnt / cycles);
  const char *type_names[6] = {"Compute", "Load", "Store",
                               "Branch",  "Jump", "Other"};
  const char *stage_names[5] = {"IF", "ID", "EX", "LS", "WB"};
  _Log("Instruction type counts:\n");
  for (int i = 0; i < 6; i++) {
    _Log("  %-7s : %lu\n", type_names[i], type_cnts[i]);
  }
  _Log("Instruction type stage cycles:\n");
  _Log("  %-7s  %-8s %-8s %-8s %-8s %-8s\n", "Type", stage_names[0],
       stage_names[1], stage_names[2], stage_names[3], stage_names[4]);
  for (int i = 0; i < 6; i++) {
    double denom = (type_cnts[i] == 0) ? 1.0 : (double)type_cnts[i];
    _Log("  %-7s  %-8.2f %-8.2f %-8.2f %-8.2f %-8.2f\n", type_names[i],
         type_stage_cycles[i][0] / denom, type_stage_cycles[i][1] / denom,
         type_stage_cycles[i][2] / denom, type_stage_cycles[i][3] / denom,
         type_stage_cycles[i][4] / denom);
  }
}
