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
#include "debugger.h"
#include "elf_decode.h"
#include <isa.h>
#include <stdarg.h>

enum {
  IFDEF(CONFIG_ITRACE, INST_LOG, ) IFDEF(CONFIG_MTRACE, MEM_LOG, )
      IFDEF(CONFIG_FTRACE, FUN_LOG, ) IFDEF(CONFIG_DTRACE, DEV_LOG, )
          IFDEF(CONFIG_ETRACE, EXC_LOG, ) NR_LOG
};

typedef struct ring_log_file {
  int buf_head;
  char name[CONFIG_LOG_ENTRY_LEN];
  char log[CONFIG_RING_LEN][CONFIG_LOG_ENTRY_LEN];
} ring_log_file;

fun_list *funs = NULL;
ring_log_file ring_logs[NR_LOG];

static void file_name_extend(char *extend_name, const char *base_name,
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
  // static int func_cnt = 0;
  // if (func_cnt++ == 4000)
  //   Assert(0, "format");
  fun_list *cur = funs;
  while (cur) {
    if ((dnpc >= cur->pc) && (dnpc < cur->pc + cur->size))
      break;
    cur = cur->next;
  }
  if (type)
    call_cnt++;
  else
    call_cnt = call_cnt > 0 ? call_cnt - 1 : 0;
  if (cur)
    ring_log_write(FUN_LOG, "0x%08X[%d]:%s[%s@0x%08X]\n", pc, call_cnt,
                   type ? "CALL" : "RET ", cur->name, dnpc);
  else {
    error_log("Function not found at pc = 0x%08X, for dnpc = 0x%08X", pc, dnpc);
  }
  return;
}

void trace_step(DebugInfo *info) {
#ifdef CONFIG_ITRACE
  ring_log_write(INST_LOG, "%s\n", info->s->logbuf);
#endif

#ifdef CONFIG_MTRACE
  if (info->in_mem_flag) {
    if (info->paddrw_flag)
      ring_log_write(MEM_LOG,
                     "WRITE PMEM %s: pc = " FMT_WORD ", addr = " FMT_PADDR
                     ", len = %d, data = %d\n",
                     info->dev_name, info->s->pc, info->paddr, info->len,
                     info->data);
    if (info->paddrr_flag)
      ring_log_write(MEM_LOG,
                     "READ PMEM %s: pc = " FMT_WORD ", addr = " FMT_PADDR
                     ", len = %d, data = %d\n",
                     info->dev_name, info->s->pc, info->paddr, info->len,
                     info->data);
  }
#endif

#ifdef CONFIG_DTRACE
  if (!info->in_mem_flag) {
    if (info->paddrw_flag)
      ring_log_write(DEV_LOG,
                     "WRITE DEV %s: pc = " FMT_WORD ", addr = " FMT_PADDR
                     ", len = %d, data = %d\n",
                     info->dev_name, info->s->pc, info->paddr, info->len,
                     info->data);
    if (info->paddrr_flag)
      ring_log_write(DEV_LOG,
                     "READ  DEV %s: pc = " FMT_WORD ", addr = " FMT_PADDR
                     ", len = %d, data = %d\n",
                     info->dev_name, info->s->pc, info->paddr, info->len,
                     info->data);
  }
#endif

#ifdef CONFIG_FTRACE
  if (info->call_flag)
    fun_log_write(info->s->pc, info->s->dnpc, true);
  if (info->ret_flag)
    fun_log_write(info->s->pc, info->s->dnpc, false);
#endif

#ifdef CONFIG_ETRACE
  if (info->exc_flag)
    ring_log_write(EXC_LOG,
                   "Exception at pc = " FMT_WORD ", mstatus:" FMT_WORD
                   ", mcause:" FMT_WORD ", mtvec:" FMT_WORD "\n",
                   info->s->pc, info->cpu->csr[MSTATUS], info->cpu->csr[MCAUSE],
                   info->cpu->csr[MTVEC]);
  if (info->mret_flag)
    ring_log_write(EXC_LOG,
                   "MRET at pc = " FMT_WORD ", mstatus:" FMT_WORD
                   ", return to:" FMT_WORD "\n",
                   info->s->pc, info->cpu->csr[MSTATUS], info->s->dnpc);
#endif
}
