/***************************************************************************************
 * Copyright (c) 2014-2024 Zihao Yu, Nanjing University
 *
 * NEMU is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan
 * PSL v2. You may obtain a copy of Mulan PSL v2 at:
 *          http://license.coscl.org.cn/MulanPSL2
 *
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY
 * KIND, EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO
 * NON-INFRINGEMENT, MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 *
 * See the Mulan PSL v2 for more details.
 ***************************************************************************************/

#ifndef __ISA_DEF_H__
#define __ISA_DEF_H__

#include <common.h>

/*----------regs----------*/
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
static inline int check_gpr_idx(int idx) {
  IFDEF(CONFIG_RT_CHECK, assert(idx >= 0 && idx < MUXDEF(CONFIG_RVE, 16, 32)));
  return idx;
}
static inline int check_csr_idx(int idx) {
  for (int i = 0; i < NR_CSR; i++)
    if (csr_num[i] == idx)
      return i;
  panic("Unhandled CSR index: 0x%x", idx);
}
#define gpr(idx) (cpu.gpr[check_gpr_idx(idx)])
#define csr(idx) (cpu.csr[check_csr_idx(idx)])
#define gpr_name(idx) (gprs[check_gpr_idx(idx)])
#define csr_name(idx) (csrs[check_csr_idx(idx)])

/*----------cpu----------*/
typedef struct {
  word_t gpr[32];
  word_t csr[NR_CSR];
  vaddr_t pc;
} MUXDEF(CONFIG_RV64, riscv64_CPU_state, riscv32_CPU_state);

/*----------decode----------*/
typedef struct {
  word_t inst;
} MUXDEF(CONFIG_RV64, riscv64_ISADecodeInfo, riscv32_ISADecodeInfo);

/*----------mmu----------*/
#define isa_mmu_check(vaddr, len, type) (MMU_DIRECT)

#endif
