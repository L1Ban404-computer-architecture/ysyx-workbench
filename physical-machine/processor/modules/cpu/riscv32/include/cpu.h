#ifndef __CPU_H__
#define __CPU_H__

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

CPU_state *init_cpu(char *log_file);
void decode_and_execute();
#endif