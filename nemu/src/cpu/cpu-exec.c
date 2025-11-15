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

#include <cpu/cpu.h>
#include <cpu/decode.h>
#include <cpu/difftest.h>
#include <macro.h>
#include <utils.h>

/* The assembly code of instructions executed is only output to the screen
 * when the number of instructions executed is less than this value.
 * This is useful when you use the `si' command.
 * You can modify this value as you want.
 */
#define MAX_INST_TO_PRINT 10

void fun_log_write(vaddr_t pc, vaddr_t dnpc, bool type);

void trace_step(Decode *s) {
#ifdef CONFIG_ITRACE
  char *p = s->logbuf;
  p += snprintf(p, sizeof(s->logbuf), FMT_WORD ":", s->pc);
  int ilen = s->snpc - s->pc;
  int i;
  uint8_t *inst = (uint8_t *)&s->isa.inst;

#ifdef CONFIG_ISA_x86
  for (i = 0; i < ilen; i++) {
#else
  for (i = ilen - 1; i >= 0; i--) {
#endif
    p += snprintf(p, 4, " %02x", inst[i]);
  }
  int ilen_max = MUXDEF(CONFIG_ISA_x86, 8, 4);
  int space_len = ilen_max - ilen;
  if (space_len < 0)
    space_len = 0;
  space_len = space_len * 3 + 1;
  memset(p, ' ', space_len);
  p += space_len;

  void disassemble(char *str, int size, uint64_t pc, uint8_t *code, int nbyte);
  disassemble(p, s->logbuf + sizeof(s->logbuf) - p,
              MUXDEF(CONFIG_ISA_x86, s->snpc, s->pc), (uint8_t *)&s->isa.inst,
              ilen);
#endif

  IFDEF(CONFIG_ITRACE, puts(s->logbuf));
#ifdef CONFIG_FTRACE
  extern bool ret_flag, call_flag;
  if (call_flag)
    fun_log_write(s->pc, s->dnpc, true);
  if (ret_flag)
    fun_log_write(s->pc, s->dnpc, false);
#endif

#ifdef CONFIG_ETRACE
  extern bool exc_flag, mret_flag;
  if (exc_flag)
    ring_log_write(EXC_LOG,
                   "Exception at pc = " FMT_WORD ", mstatus:" FMT_WORD
                   ", mcause:" FMT_WORD ", mtvec:" FMT_WORD "\n",
                   s->pc, cpu.csr[MSTATUS], cpu.csr[MCAUSE], cpu.csr[MTVEC]);
  if (mret_flag)
    ring_log_write(EXC_LOG,
                   "MRET at pc = " FMT_WORD ", mstatus:" FMT_WORD
                   ", return to:" FMT_WORD "\n",
                   s->pc, cpu.csr[MSTATUS], s->dnpc);
#endif
}
