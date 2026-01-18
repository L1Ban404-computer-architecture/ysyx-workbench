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
#include <memory/paddr.h>
#include <platform.h>

__EXPORT void difftest_memcpy(paddr_t addr, void *buf, size_t n,
                              bool direction) {
  extern void init_device();
  init_device();
  if (direction == DIFFTEST_TO_REF)
    memcpy(guest_to_host(addr), buf, n);
  else if (direction == DIFFTEST_TO_DUT)
    memcpy(buf, guest_to_host(addr), n);
  else
    assert(0);
}

__EXPORT void difftest_regcpy(void *dut, bool direction) {
  extern CPU_state cpu;
  if (direction == DIFFTEST_TO_REF)
    memcpy(&cpu, dut, sizeof(cpu));
  else if (direction == DIFFTEST_TO_DUT)
    memcpy(dut, &cpu, sizeof(cpu));
  else
    assert(0);
}

__EXPORT void difftest_exec(uint64_t n) { engine_exec(n); }

__EXPORT void difftest_raise_intr(word_t NO) { assert(0); }

__EXPORT void difftest_init(int port) {
  uint8_t *init_mem(char *img_file);
  void init_cpu(const char *wave_file);
  // init_mem(NULL);
  /* Perform ISA dependent initialization. */
  init_cpu(NULL);
}
