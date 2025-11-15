#ifndef __INFO_H__
#define __INFO_H__
#include "common.h"
#include "cpu.h"

enum {
  MACHINE_RUNNING,
  MACHINE_STOP,
  MACHINE_END,
  MACHINE_ABORT,
  MACHINE_QUIT
};
typedef struct {
  volatile int state;
  vaddr_t halt_pc;
  uint32_t halt_ret;
} MachineState;

typedef struct {
  CPU_state *cpu;
  vaddr_t dnpc;
  word_t inst;
  uint8_t *pmem;

  bool fun_call;
  bool fun_ret;

  bool ecall;
  bool mret;

  bool mem_read;
  bool mem_write;
  vaddr_t mem_addr;
  word_t mem_data;
} MachineInfo;

extern MachineState machine_state;
extern MachineInfo machine_info;
#endif
