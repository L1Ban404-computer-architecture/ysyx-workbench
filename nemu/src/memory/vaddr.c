/***************************************************************************************
 * Copyright (c) 2014-2024 Zihao Yu, Nanjing University
 *
 * NEMU is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan
 *PSL v2. You may obtain a copy of Mulan PSL v2 at:
 *          http://license.coscl.org.cn/MulanPSL2
 *
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY
 *KIND, EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO
 *NON-INFRINGEMENT, MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 *
 * See the Mulan PSL v2 for more details.
 ***************************************************************************************/

#include <isa.h>
#include <memory/paddr.h>
#include <utils.h>

word_t vaddr_ifetch(vaddr_t addr, int len) {
  word_t ret = paddr_read(addr, len);
  IFDEF(CONFIG_MTRACE,
        ring_log_write(MEM_LOG,
                       "READ  INST: pc = " FMT_WORD ", addr = " FMT_PADDR
                       ", len = %d, data = %d\n",
                       cpu.pc, addr, len, ret);)
  return ret;
}

word_t vaddr_read(vaddr_t addr, int len) {
  word_t ret = paddr_read(addr, len);
  IFDEF(CONFIG_MTRACE,
        ring_log_write(MEM_LOG,
                       "READ  PMEM: pc = " FMT_WORD ", addr = " FMT_PADDR
                       ", len = %d, data = %d\n",
                       cpu.pc, addr, len, ret);)
  return ret;
}

void vaddr_write(vaddr_t addr, int len, word_t data) {
  paddr_write(addr, len, data);
  IFDEF(CONFIG_MTRACE,
        ring_log_write(MEM_LOG,
                       "WRITE PMEM: pc = " FMT_WORD ", addr = " FMT_PADDR
                       ", len = %d, data = %d\n",
                       cpu.pc, addr, len, data);)
}
