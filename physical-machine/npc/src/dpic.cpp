#include <Vtop.h>
#include <cstdio>
#include <debugger.h>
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

void ls_update(unsigned char readEn, unsigned char writeEn, unsigned char addr,
               unsigned char byteCon, unsigned char sign, int rdata,
               int wdata) {
#ifdef CONFIG_DIFFTEST
  difftest_skip_ref();
#endif

#if defined(CONFIG_MTRACE) || defined(CONFIG_DTRACE)
  // 地址映射表结构
  struct AddressRange {
    uint32_t start;
    uint32_t end;
    const char *name;
    bool is_memory;
  };

  // 地址映射表定义
  static const AddressRange addr_map[] = {
      {0x02000000, 0x0200ffff, "CLINT", false},
      {0x0f000000, 0x0fffffff, "SRAM", true},
      {0x10000000, 0x10000fff, "UART", false},
      {0x20000000, 0x20000fff, "MROM", true},
      {0x21000000, 0x211fffff, "VGA", false},
      {0x30000000, 0x3fffffff, "Flash", true},
      {0x40000000, 0x7fffffff, "ChipLink MMIO", false},
      {0x80000000, 0x9fffffff, "PSRAM", true},
      {0xa0000000, 0xbfffffff, "SDRAM", true},
      {0xc0000000, 0xffffffff, "ChipLink MEM", true}};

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

  if (!debug_info.in_mem_flag) {
    if (debug_info.paddrw_flag)
      printf("WRITE DEV %s: pc = " FMT_WORD ", addr = " FMT_PADDR
             ", len = %d, data = %d\n",
             debug_info.dev_name, debug_info.s->pc, debug_info.paddr,
             debug_info.len, debug_info.data);
    if (debug_info.paddrr_flag)
      printf("READ  DEV %s: pc = " FMT_WORD ", addr = " FMT_PADDR
             ", len = %d, data = %d\n",
             debug_info.dev_name, debug_info.s->pc, debug_info.paddr,
             debug_info.len, debug_info.data);
  }
}
}