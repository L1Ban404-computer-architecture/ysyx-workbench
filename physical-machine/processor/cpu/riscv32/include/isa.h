#ifndef __ISA_RISCV_H__
#define __ISA_RISCV_H__

#include "common.h"

extern const char *gprs[];
extern const char *csrs[];
extern const int csr_num[];
enum {
  MSTATUS,
  MCYCLE,
  MCYCLEH,
  MCAUSE,
  MTVEC,
  MEPC,
  MVENDORID,
  MARCHID,
  NR_CSR
};
typedef struct {
  word_t gpr[MUXDEF(CONFIG_RVE, 16, 32)];
  word_t csr[NR_CSR];
  vaddr_t pc;
} CPU_state;

#endif