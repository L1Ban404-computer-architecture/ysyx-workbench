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
#include <common.h>
#include <cpu/decode.h>
#include <log.h>
#include <stdbool.h>
#include <stdio.h>

extern uint64_t g_nr_guest_inst;

#ifndef CONFIG_TARGET_AM
FILE *log_fp = NULL;
FILE *mem_log_fp = NULL;
FILE *ring_log_fp = NULL;
FILE *fun_log_fp = NULL;
FILE *dev_log_fp = NULL;
FILE *exc_log_fp = NULL;

char ring_log[CONFIG_RING_LEN][256];
int ring_log_now = 0;
fun_list *funs = NULL;
char fun_mes[512];

/* helper: create a filename by inserting `suffix` before the last dot of
   `log_file`, open it for writing and return the FILE*. The chosen filename
   is stored in mem_log_file for later logging. */
FILE *open_log_with_suffix(const char *log_file, const char *suffix) {
  if (log_file == NULL)
    return NULL;
  char log_file_name[256];
  char *dot = strrchr(log_file, '.');
  if (dot == NULL)
    return NULL;
  size_t prefix_len = dot - log_file;
  snprintf(log_file_name, sizeof(log_file_name), "%.*s%s%s", (int)prefix_len,
           log_file, suffix, dot);
  FILE *fp = fopen(log_file_name, "w");
  Assert(fp, "Can not open '%s'", log_file_name);
  return fp;
}

void init_log(const char *log_file) {
  log_fp = stdout;
  if (log_file != NULL) {
    FILE *fp = fopen(log_file, "w");
    Assert(fp, "Can not open '%s'", log_file);
    log_fp = fp;
  }
  Log("Log is written to %s", log_file ? log_file : "stdout");
}

void init_ring_log_file(const char *log_file) {
#ifdef CONFIG_ITRACE
  ring_log_fp = open_log_with_suffix(log_file, "-ring");
  if (ring_log_fp == NULL)
    ring_log_fp = stdout;
  Log("Ring log is written to %s with suffix -ring",
      ring_log_fp == stdout ? "stdout" : log_file);
#endif
}

void init_mem_log_file(const char *log_file) {
#ifdef CONFIG_MTRACE
  mem_log_fp = open_log_with_suffix(log_file, "-mem");
  if (mem_log_fp == NULL)
    mem_log_fp = stdout;
  Log("Memory log is written to %s with suffix -mem",
      mem_log_fp == stdout ? "stdout" : log_file);
#endif
}

void init_fun_log_file(const char *log_file, const char *elf_file) {
#ifdef CONFIG_FTRACE
  fun_log_fp = open_log_with_suffix(log_file, "-fun");
  if (fun_log_fp == NULL)
    fun_log_fp = stdout;
  if (elf_file != NULL)
    funs = elf_decode(elf_file);
  Log("Function log is written to %s with suffix -fun",
      log_file ? "stdout" : log_file);
#endif
}

void init_dev_log_file(const char *log_file) {
#ifdef CONFIG_DTRACE
  dev_log_fp = open_log_with_suffix(log_file, "-dev");
  if (dev_log_fp == NULL)
    dev_log_fp = stdout;
  Log("Device log is written to %s with suffix -dev",
      dev_log_fp == stdout ? "stdout" : log_file);
#endif
}

void init_exc_log_file(const char *log_file) {
#ifdef CONFIG_ETRACE
  exc_log_fp = open_log_with_suffix(log_file, "-exc");
  if (exc_log_fp == NULL)
    exc_log_fp = stdout;
  Log("Exception log is written to %s with suffix -exc",
      exc_log_fp == stdout ? "stdout" : log_file);
#endif
}

void ring_log_output() {
#ifdef CONFIG_ITRACE
  assert(ring_log_fp);
  for (int i = 0; i < CONFIG_RING_LEN; i++) {
    fprintf(ring_log_fp, "%s", ring_log[(ring_log_now + i) % CONFIG_RING_LEN]);
  }
  fflush(ring_log_fp);
#endif
}

void get_fun_mes(Decode *s, bool type) {
  static int call_cnt = 0;
  fun_list *cur = funs;
  while (cur) {
    if ((s->dnpc >= cur->pc) && (s->dnpc < cur->pc + cur->size))
      break;
    cur = cur->next;
  }
  assert(cur);
  if (!type)
    call_cnt = call_cnt > 0 ? call_cnt - 1 : 0;
  snprintf(fun_mes, sizeof(fun_mes), "0x%08X:%*s%s[%s@0x%08X]\n", cpu.pc,
           1 + call_cnt * 2, " ", type ? "CALL" : "RET ", cur->name, s->dnpc);
  if (type)
    call_cnt++;
  return;
}

bool log_enable() {
  return MUXDEF(CONFIG_TRACE,
                (g_nr_guest_inst >= CONFIG_TRACE_START) &&
                    (g_nr_guest_inst <= CONFIG_TRACE_END),
                false);
}
bool fun_log_enable() {
  return MUXDEF(CONFIG_FTRACE,
                (g_nr_guest_inst >= CONFIG_TRACE_START) &&
                    (g_nr_guest_inst <= CONFIG_TRACE_END),
                false);
}
bool mem_log_enable() {
  return MUXDEF(CONFIG_MTRACE,
                (g_nr_guest_inst >= CONFIG_TRACE_START) &&
                    (g_nr_guest_inst <= CONFIG_TRACE_END),
                false);
}
bool dev_log_enable() {
  return MUXDEF(CONFIG_DTRACE,
                (g_nr_guest_inst >= CONFIG_TRACE_START) &&
                    (g_nr_guest_inst <= CONFIG_TRACE_END),
                false);
}
bool exc_log_enable() {
  return MUXDEF(CONFIG_ETRACE,
                (g_nr_guest_inst >= CONFIG_TRACE_START) &&
                    (g_nr_guest_inst <= CONFIG_TRACE_END),
                false);
}

void close_log_files() {
  ring_log_output();
#ifdef CONFIG_ITRACE
  if (ring_log_fp && ring_log_fp != stdout) {
    fclose(ring_log_fp);
    ring_log_fp = NULL;
  }
#endif
#ifdef CONFIG_MTRACE
  if (mem_log_fp && mem_log_fp != stdout) {
    fclose(mem_log_fp);
    mem_log_fp = NULL;
  }
#endif
#ifdef CONFIG_FTRACE
  if (fun_log_fp && fun_log_fp != stdout) {
    fclose(fun_log_fp);
    fun_log_fp = NULL;
  }
#endif
#ifdef CONFIG_DTRACE
  if (dev_log_fp && dev_log_fp != stdout) {
    fclose(dev_log_fp);
    dev_log_fp = NULL;
  }
#endif
#ifdef CONFIG_ETRACE
  if (exc_log_fp && exc_log_fp != stdout) {
    fclose(exc_log_fp);
    exc_log_fp = NULL;
  }
#endif
}
#endif