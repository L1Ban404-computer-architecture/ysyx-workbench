#include "common/debug.h"
#include <Vtop.h>
#include <cassert>
#include <cstdint>
#include <debugger.h>
#include <memory.h>
#include <pip-stage.h>
#include <platform.h>

pip_stage pip_stages;
extern CPU_state cpu;
extern uint64_t cycles;
extern DebugInfo debug_info;

static uint64_t thiscycles = 0;

extern "C" {

void flash_read(int32_t addr, int32_t *data) {
  Assert(addr < CONFIG_MSIZE, "physical address is out of bound");
  *data = *(int32_t *)(pmem + (addr & ~3));
}
void mrom_read(int32_t addr, int32_t *data) { assert(0); }

void resetfun() {
#ifdef CONFIG_DIFFTEST
  difftest_skip_ref();
#endif
}

void cpu_csr_update(const svOpenArrayHandle regs_array) {
  int left = svLow(regs_array, 1);
  int right = svHigh(regs_array, 1);
  for (int i = left; i <= right; i++) {
    cpu.csr[i] = *(uint32_t *)svGetArrElemPtr1(regs_array, i);
  }
}

uint32_t mem_access(int32_t addr, int32_t wdata, uint8_t wmask, uint8_t wen) {
  if (wen) {
    paddr_write((paddr_t)addr, (word_t)wdata, wmask);
    return 0;
  } else {
    return (uint32_t)paddr_read((paddr_t)addr, 4);
  }
}

void instBeginSync(int32_t pc) {
  pip_stages.cyclesbegin = cycles;
  pip_stages.pc = pc;
  thiscycles = cycles;
}

void ifSync(int32_t inst, uint8_t resp) {
  Assert(resp == 0, "IF stage got error response %d", resp);
  // ebreak
  if (inst == 0x00100073)
    set_engine_state(ENGINE_END, pip_stages.pc, cpu.gpr[10]);
  pip_stages.ifcost = cycles - thiscycles;
  pip_stages.inst = inst;
  thiscycles = cycles;
}

void idSync(uint8_t invalidInst) {
  Assert(invalidInst == 0, "invalid opcode(PC = " FMT_WORD "):\n",
         pip_stages.pc);
  pip_stages.idcost = cycles - thiscycles;
  thiscycles = cycles;
}

void exSync(uint8_t memRen, uint8_t rsize, uint8_t memWen, int32_t memAddr) {
  if (memRen || memWen) {
    bool in_mem = false;
    const char *dev_name = "";
    // 查找地址对应的设备或内存
    for (int i = 0; i < ADDR_MAP_NUM; i++) {
      if ((paddr_t)memAddr >= addr_map[i].start &&
          (paddr_t)memAddr <= addr_map[i].end) {
        dev_name = addr_map[i].name;
        in_mem = addr_map[i].is_memory;
        break;
      }
    }
#ifdef CONFIG_DIFFTEST
    if (!in_mem) {
      difftest_skip_ref();
    }
#endif
#if defined(CONFIG_MTRACE) || defined(CONFIG_DTRACE)
    debug_info.in_mem_flag = in_mem;
    debug_info.paddrr_flag = memRen;
    debug_info.len = rsize;
    debug_info.paddrw_flag = memWen;
    debug_info.paddr = memAddr;
    IFDEF(CONFIG_DTRACE, debug_info.dev_name = dev_name;)
#endif
  }
  pip_stages.excost = cycles - thiscycles;
  thiscycles = cycles;
}

void lsSync(int32_t memRdata, int32_t memWdata, uint8_t memWstrb,
            uint8_t resp) {
  Assert(resp == 0, "LS stage got error response %d", resp);
#if defined(CONFIG_MTRACE) || defined(CONFIG_DTRACE)
  debug_info.data = debug_info.paddrr_flag ? memRdata : memWdata;
#endif
  pip_stages.lscost = cycles - thiscycles;
  thiscycles = cycles;
}

void pcWriteSync(int32_t pc) {
  cpu.pc = pc;
  pip_stages.wbcost = cycles - thiscycles;
  thiscycles = cycles;
  pip_stages.endflag = true;
}

void gprWriteSync(uint8_t rd, int32_t data) { cpu.gpr[rd] = data; }

} // extern "C"