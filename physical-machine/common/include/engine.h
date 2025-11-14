#ifndef __STATE_H__
#define __STATE_H__
#include "common.h"
#include "isa.h"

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
  MachineState *state;

  uint32_t dnpc;
  uint32_t inst;

  bool ftrace_call;
  bool ftrace_ret;

  bool etrace_call;
  bool etrace_ret;

  bool mtrace_read;
  bool mtrace_write;
  uint32_t mtrace_addr;
  uint32_t mtrace_data;
} MachineInfo;

#endif
