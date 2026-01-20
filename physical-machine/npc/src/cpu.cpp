#include <Vtop.h>
#include <cpu/decode.h>
#include <cstdint>
#include <debugger.h>
#include <isa.h>
#include <memory/paddr.h>
#include <platform.h>
#include <sys/types.h>
#include <verilated.h>
#include <verilated_fst_c.h>
#define MAX_CYCLES -1L

extern CPU_state cpu;
bool haltflag = false;
bool invflag = false;
bool updateflag = false;
uint64_t cycles = 0;
DebugInfo debug_info;

uint32_t inst = 0;
VerilatedContext *contextp = nullptr;
Vtop *top = nullptr;
VerilatedFstC *tfp = nullptr;

static void invalid_inst(vaddr_t thispc) {
  uint32_t temp[2];
  vaddr_t pc = thispc;
  temp[0] = paddr_ifetch(pc, 4);
  temp[1] = paddr_ifetch(pc + 4, 4);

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
  contextp->timeInc(5);
  tfp->dump(contextp->time());
  top->clock = 1;
  top->eval();
  contextp->timeInc(5);
  tfp->dump(contextp->time());
  cycles++;
}

extern "C" void cpu_exec_once(Decode *s) {
  haltflag = false;
  invflag = false;
  updateflag = false;
  debug_info = (DebugInfo){.cpu = &cpu, .s = s};
  s->pc = cpu.pc;
  s->isa.inst = paddr_ifetch(cpu.pc, 4);

  // Execute cycles until an instruction is retired
  while (!updateflag && cycles < MAX_CYCLES && is_running()) {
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
  if (MAX_CYCLES > 0 && cycles >= MAX_CYCLES) {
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

// engine-API
extern "C" void init_cpu(const char *wave_file) {
  contextp = new VerilatedContext;
  top = new Vtop{contextp};
  tfp = new VerilatedFstC;
  Verilated::traceEverOn(true); // Trace enabled
  top->trace(tfp, 99);          // Trace signals
  tfp->open(wave_file);         // Output FST file
  top->reset = 1;
  cpu_exec_cycle();
  top->reset = 0;
}
extern "C" void close_cpu() {
  tfp->close();
  delete top;
  delete contextp;
}

// DPI-C
extern "C" int mem_read(int raddr) { return paddr_read(raddr, 4); }
extern "C" void mem_write(int waddr, int wdata, char bytenum) {
  paddr_write(waddr, bytenum, wdata);
}
extern "C" void flash_read(int32_t addr, int32_t *data) { assert(0); }
extern "C" void mrom_read(int32_t addr, int32_t *data) {
  *data = paddr_read(addr & ~4, 4);
}
extern "C" void invalid() {
  invflag = true;
#ifdef CONFIG_DIFFTEST
  difftest_skip_ref();
#endif
};
extern "C" void halt() {
  haltflag = true;
#ifdef CONFIG_DIFFTEST
  difftest_skip_ref();
#endif
}
extern "C" void resetfun() {
#ifdef CONFIG_DIFFTEST
  difftest_skip_ref();
#endif
}
extern "C" void npc_excp(int pc, int cause, int tval) {
  set_engine_state(ENGINE_ABORT, pc, cause);
  error_log("NPC received exception at PC = " FMT_WORD
            ", cause = %d, tval = " FMT_WORD "\n",
            pc, cause, tval);
};

extern "C" void cpu_pc_update(int pc) {
  cpu.pc = pc;
  updateflag = true;
}
extern "C" void cpu_gpr_update(const svOpenArrayHandle regs_array) {
  int left = svLow(regs_array, 1);
  int right = svHigh(regs_array, 1);
  for (int i = left; i <= right; i++) {
    cpu.gpr[i] = *(uint32_t *)svGetArrElemPtr1(regs_array, i);
  }
}
extern "C" void cpu_csr_update(const svOpenArrayHandle regs_array) {
  int left = svLow(regs_array, 1);
  int right = svHigh(regs_array, 1);
  for (int i = left; i <= right; i++) {
    cpu.csr[i] = *(uint32_t *)svGetArrElemPtr1(regs_array, i);
  }
}
extern "C" void dev_update(int dev_type, int dev_write, int dev_addr,
                           int dev_data) {
#ifdef CONFIG_DIFFTEST
  difftest_skip_ref();
#endif
#ifdef CONFIG_DTRACE
  debug_info.paddrw_flag = dev_write;
  debug_info.paddr = dev_addr;
  debug_info.in_mem_flag = false;
  debug_info.data = dev_data;
  if (dev_type == 1)
    debug_info.dev_name = "UART";
  else if (dev_type == 2)
    debug_info.dev_name = "CLINT";
#endif
}