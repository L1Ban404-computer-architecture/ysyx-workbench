#include <Vtop.h>
#include <cstdio>
#include <debugger.h>
#include <map.h>
#include <memory/paddr.h>
#include <platform.h>

extern CPU_state cpu;
extern DebugInfo debug_info;

extern "C" {

void flash_read(int32_t addr, int32_t *data) { assert(0); }
void mrom_read(int32_t addr, int32_t *data) {
  *data = paddr_read(addr & ~3, 4);
}

void invalid() {
  extern bool invflag;
  invflag = true;
#ifdef CONFIG_DIFFTEST
  difftest_skip_ref();
#endif
};
void halt() {
  extern bool haltflag;
  haltflag = true;
#ifdef CONFIG_DIFFTEST
  difftest_skip_ref();
#endif
}
void resetfun() {
#ifdef CONFIG_DIFFTEST
  difftest_skip_ref();
#endif
}
void npc_excp(int pc, int cause, int tval) {
  set_engine_state(ENGINE_ABORT, pc, cause);
  error_log("NPC received exception at PC = " FMT_WORD
            ", cause = %d, tval = " FMT_WORD "\n",
            pc, cause, tval);
};

void cpu_pc_update(int pc) {
  extern bool updateflag;
  cpu.pc = pc;
  updateflag = true;
}
void cpu_gpr_update(const svOpenArrayHandle regs_array) {
  int left = svLow(regs_array, 1);
  int right = svHigh(regs_array, 1);
  for (int i = left; i <= right; i++) {
    cpu.gpr[i] = *(uint32_t *)svGetArrElemPtr1(regs_array, i);
  }
}
void cpu_csr_update(const svOpenArrayHandle regs_array) {
  int left = svLow(regs_array, 1);
  int right = svHigh(regs_array, 1);
  for (int i = left; i <= right; i++) {
    cpu.csr[i] = *(uint32_t *)svGetArrElemPtr1(regs_array, i);
  }
}

void ls_update(unsigned char readEn, unsigned char writeEn, int addr,
               unsigned char byteCon, unsigned char sign, int rdata,
               int wdata) {
#ifdef CONFIG_DIFFTEST
  difftest_skip_ref();
#endif

#if defined(CONFIG_MTRACE) || defined(CONFIG_DTRACE)
  bool in_mem = false;
  const char *dev_name = "";

  // 查找地址对应的设备或内存
  uint32_t full_addr = (uint32_t)addr;
  for (int i = 0; i < sizeof(addr_map) / sizeof(addr_map[0]); i++) {
    if (full_addr >= addr_map[i].start && full_addr <= addr_map[i].end) {
      dev_name = addr_map[i].name;
      in_mem = addr_map[i].is_memory;
      break;
    }
  }
  debug_info.in_mem_flag = in_mem;
  debug_info.paddrr_flag = readEn;
  debug_info.paddrw_flag = writeEn;
  debug_info.len = byteCon;
  debug_info.paddr = addr;
  debug_info.data = readEn ? rdata : wdata;
  IFDEF(CONFIG_DTRACE, debug_info.dev_name = dev_name;)
#endif
}
}