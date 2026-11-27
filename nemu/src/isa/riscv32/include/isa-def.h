#ifndef NEMU_RISCV32_ISA_DEF_H
#define NEMU_RISCV32_ISA_DEF_H

#include "arch/isa.h"
#include "common.h"

typedef struct {
  word_t gpr[CONFIG_GPR_COUNT];
  vaddr_t pc;
  word_t mstatus;
  vaddr_t mtvec;
  vaddr_t mepc;
  word_t mcause;
  word_t mtval;
} CPU_state;

typedef struct {
  word_t inst;
} ISADecodeInfo;

#endif
