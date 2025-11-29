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

#include <isa.h>
const char *gprs[] = {"$0", "ra", "sp",  "gp",  "tp", "t0", "t1", "t2",
                      "s0", "s1", "a0",  "a1",  "a2", "a3", "a4", "a5",
                      "a6", "a7", "s2",  "s3",  "s4", "s5", "s6", "s7",
                      "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6"};

const char *csrs[] = {
    "MSTATUS", "MCYCLE", "MCYCLEH",   "MCAUSE",
    "MTVEC",   "MEPC",   "MVENDORID", "MARCHID",
};
const int csr_num[] = {
    0x300, 0xb00, 0xb80, 0x342, 0x305, 0x341, 0xf11, 0xf12,
};
void isa_reg_display(CPU_state *cpu) {
  for (size_t i = 0; i < sizeof(gprs) / sizeof(gprs[0]); i++) {
    printf("%-3s: 0X%08X\n", gprs[i], cpu->gpr[i]);
  }
  printf("%-3s: 0X%08X\n", "pc", cpu->pc);
}

word_t isa_reg_str2val(const char *s, bool *success, CPU_state *cpu) {
  if (strcmp(s, "pc") == 0) {
    *success = true;
    return cpu->pc;
  }
  int i = 0;
  for (i = 0; i < sizeof(gprs) / sizeof(gprs[0]); i++) {
    if (strcmp(s, gprs[i]) == 0) {
      *success = true;
      return cpu->gpr[i];
    }
  }
  if (i == sizeof(gprs) / sizeof(gprs[0])) {
    printf("No matching register\n");
    *success = false;
  }
  return 0;
}
