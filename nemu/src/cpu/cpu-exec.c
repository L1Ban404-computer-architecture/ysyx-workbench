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
  IFDEF(CONFIG_ITRACE, ring_log_write(INST_LOG, "%s\n", s->logbuf);)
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
