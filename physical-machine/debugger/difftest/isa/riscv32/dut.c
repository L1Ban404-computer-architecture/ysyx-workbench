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

#include <difftest.h>
#include <isa.h>
#include <stdbool.h>

bool isa_difftest_checkregs(CPU_state *dut, CPU_state *ref, vaddr_t pc) {
  for (int i = 0; i < MUXDEF(CONFIG_RVE, 16, 32); i++) {
    if (!difftest_check_reg(gprs[i], pc, ref->gpr[i], dut->gpr[i])) {
      return true;
    }
  }
#ifdef CONFIG_DIFFTEST_CSR
  for (int i = 0; i < NR_CSR; i++) {
    if (i == MCYCLE || i == MCYCLEH)
      continue; // skip cycle CSR check
    if (!difftest_check_reg(csrs[i], pc, ref->csr[i], dut->csr[i])) {
      return true;
    }
  }
#endif
  if (!difftest_check_reg("pc", pc, ref->pc, dut->pc))
    return true;
  return false;
}

void isa_difftest_attach() {}
