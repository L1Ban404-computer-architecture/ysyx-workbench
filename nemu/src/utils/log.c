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
 *NON-INFinstEMENT, MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 *
 * See the Mulan PSL v2 for more details.
 ***************************************************************************************/
#ifndef CONFIG_TARGET_AM

#include "debug.h"
#include <common.h>
#include <stdarg.h>
#include <utils.h>

extern uint64_t g_nr_guest_inst;
FILE *log_fp = NULL;
ring_log_file ring_logs[NR_LOG];

FILE *log_fp = NULL;
void init_log(const char *log_file) {
#ifdef CONFIG_TRACE
  log_fp = stdout;
  if (log_file != NULL) {
    FILE *fp = fopen(log_file, "w");
    Assert(fp, "Can not open '%s'", log_file);
    log_fp = fp;
  }
  Log("Log is written to %s", log_file ? log_file : "stdout");
#endif
}

void init_ring_log(const char *log_file) {
#ifdef CONFIG_TRACE
  char suffixes[NR_LOG][16] = {
      IFDEF(CONFIG_ITRACE, "-inst", ) IFDEF(CONFIG_MTRACE, "-mem", )
          IFDEF(CONFIG_FTRACE, "-fun", ) IFDEF(CONFIG_DTRACE, "-dev", )
              IFDEF(CONFIG_ETRACE, "-exc", )};
  for (int i = 0; i < NR_LOG; i++) {
    ring_logs[i].buf_head = 0;
    char extended_name[CONFIG_LOG_ENTRY_LEN] = {0};
    file_name_extend(extended_name, log_file, suffixes[i]);
    strncpy(ring_logs[i].name, extended_name, CONFIG_LOG_ENTRY_LEN);
  }
#endif
}

void log_write(const char *format, ...) {
#ifdef CONFIG_TRACE
  extern bool log_enable();
  if ((g_nr_guest_inst >= CONFIG_TRACE_START) &&
      (g_nr_guest_inst <= CONFIG_TRACE_END) && log_fp != NULL) {
    va_list args;
    va_start(args, format);
    vfprintf(log_fp, format, args);
    va_end(args);
    fflush(log_fp);
  }
#endif
}

void ring_log_write(int target, const char *format, ...) {
#ifdef CONFIG_TRACE
  if (target < 0 || target >= NR_LOG)
    return;
  char *buf = ring_logs[target].log[ring_logs[target].buf_head];
  va_list args;
  va_start(args, format);
  vsnprintf(buf, CONFIG_LOG_ENTRY_LEN, format, args);
  va_end(args);
  ring_logs[target].buf_head =
      (ring_logs[target].buf_head + 1) % CONFIG_RING_LEN;
#endif
}

void fun_log_write(vaddr_t pc, vaddr_t dnpc, bool type) {
#ifdef CONFIG_FTRACE
  extern fun_list *funs;
  static int call_cnt = 0;
  fun_list *cur = funs;
  while (cur) {
    if ((dnpc >= cur->pc) && (dnpc < cur->pc + cur->size))
      break;
    cur = cur->next;
  }
  Assert(cur, "Function not found\n0x%08X:%*s%s[%s@0x%08X]\n", pc,
         1 + call_cnt * 2, " ", type ? "CALL" : "RET ", cur->name, dnpc);
  if (!type)
    call_cnt = call_cnt > 0 ? call_cnt - 1 : 0;
  ring_log_write(FUN_LOG, "0x%08X:%*s%s[%s@0x%08X]\n", pc, 1 + call_cnt * 2,
                 " ", type ? "CALL" : "RET ", cur->name, dnpc);
  if (type)
    call_cnt++;
#endif
}

void output_ring_log() {
#ifdef CONFIG_TRACE
  for (int i = 0; i < NR_LOG; i++) {
    FILE *fp = fopen(ring_logs[i].name, "w");
    Assert(fp, "Can not open '%s'", ring_logs[i].name);
    for (int j = 0; j < CONFIG_RING_LEN; j++) {
      fprintf(fp, "%s",
              ring_logs[i].log[(ring_logs[i].buf_head + j) % CONFIG_RING_LEN]);
    }
    fclose(fp);
  }
#endif
}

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

#endif