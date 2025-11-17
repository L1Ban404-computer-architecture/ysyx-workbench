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

#include "debug.h"
#include <cpu/decode.h>
#include <cpu/difftest.h>
#include <macro.h>
#include <stdarg.h>
#include <stdint.h>
#include <utils.h>

fun_list *funs = NULL;
ring_log_file ring_logs[NR_LOG];

void file_name_extend(char *extend_name, const char *base_name,
                      const char *suffix) {
  if (base_name == NULL)
    return;
  char *dot = strrchr(base_name, '.');
  if (dot == NULL)
    return;
  size_t prefix_len = dot - base_name;
  int len = snprintf(extend_name, CONFIG_LOG_ENTRY_LEN, "%.*s%s%s",
                     (int)prefix_len, base_name, suffix, dot);
  Assert(len < CONFIG_LOG_ENTRY_LEN, "Log filename buffer overflow");
}

void init_trace(const char *elf_file, const char *trace_file) {
  assert((uint64_t)elf_file & (uint64_t)trace_file);
  funs = elf_decode(elf_file);
  char suffixes[NR_LOG][16] = {
      IFDEF(CONFIG_ITRACE, "-inst", ) IFDEF(CONFIG_MTRACE, "-mem", )
          IFDEF(CONFIG_FTRACE, "-fun", ) IFDEF(CONFIG_DTRACE, "-dev", )
              IFDEF(CONFIG_ETRACE, "-exc", )};
  for (int i = 0; i < NR_LOG; i++) {
    ring_logs[i].buf_head = 0;
    char extended_name[CONFIG_LOG_ENTRY_LEN] = {0};
    file_name_extend(extended_name, trace_file, suffixes[i]);
    strncpy(ring_logs[i].name, extended_name, CONFIG_LOG_ENTRY_LEN);
  }
}

void close_trace() {
  for (int i = 0; i < NR_LOG; i++) {
    FILE *fp = fopen(ring_logs[i].name, "w");
    Assert(fp, "Can not open '%s'", ring_logs[i].name);
    for (int j = 0; j < CONFIG_RING_LEN; j++) {
      fprintf(fp, "%s",
              ring_logs[i].log[(ring_logs[i].buf_head + j) % CONFIG_RING_LEN]);
    }
    fclose(fp);
  }
}

void ring_log_write(int target, const char *format, ...) {
  if (target < 0 || target >= NR_LOG)
    return;
  char *buf = ring_logs[target].log[ring_logs[target].buf_head];
  va_list args;
  va_start(args, format);
  vsnprintf(buf, CONFIG_LOG_ENTRY_LEN, format, args);
  va_end(args);
  ring_logs[target].buf_head =
      (ring_logs[target].buf_head + 1) % CONFIG_RING_LEN;
}

void fun_log_write(vaddr_t pc, vaddr_t dnpc, bool type) {
  extern fun_list *funs;
  static int call_cnt = 0;
  fun_list *cur = funs;
  while (cur) {
    if ((dnpc >= cur->pc) && (dnpc < cur->pc + cur->size))
      break;
    cur = cur->next;
  }
  // Assert(cur, "Function not found\n0x%08X:%*s%s[%s@0x%08X]\n", pc,
  //        1 + call_cnt * 2, " ", type ? "CALL" : "RET ", cur->name, dnpc);
  if (type)
    call_cnt++;
  else
    call_cnt = call_cnt > 0 ? call_cnt - 1 : 0;
  ring_log_write(FUN_LOG, "0x%08X[%d]:%s[%s@0x%08X]\n", pc, call_cnt,
                 type ? "CALL" : "RET ", cur->name, dnpc);
}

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
