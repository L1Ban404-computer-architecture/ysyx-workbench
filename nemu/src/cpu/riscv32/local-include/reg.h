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

#ifndef __RISCV_REG_H__
#define __RISCV_REG_H__

#include <assert.h>
#include <common.h>
#include <isa-def.h>

static inline int check_gpr_idx(int idx) {
  IFDEF(CONFIG_RT_CHECK, assert(idx >= 0 && idx < MUXDEF(CONFIG_RVE, 16, 32)));
  return idx;
}
static inline int check_csr_idx(int idx) {
  extern const int csr_num[];
  for (int i = 0; i < NR_CSR; i++)
    if (csr_num[i] == idx)
      return i;
  panic("Unhandled CSR index: 0x%x", idx);
}
#define gpr(idx) (cpu.gpr[check_gpr_idx(idx)])
#define csr(idx) (cpu.csr[check_csr_idx(idx)])
#define gpr_name(idx) (gprs[check_gpr_idx(idx)])
#define csr_name(idx) (csrs[check_csr_idx(idx)])
#endif
