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

#include "debug.h"
#include <common.h>
#include <cpu/decode.h>
#include <log.h>
#include <stdbool.h>
#include <stdio.h>

extern uint64_t g_nr_guest_inst;

#ifndef CONFIG_TARGET_AM

FILE *log_fp = NULL;
void init_log(const char *log_file) {
  log_fp = stdout;
  if (log_file != NULL) {
    FILE *fp = fopen(log_file, "w");
    Assert(fp, "Can not open '%s'", log_file);
    log_fp = fp;
  }
  Log("Log is written to %s", log_file ? log_file : "stdout");
}

#define TRACE_TARGET_LIST                                                      \
  IFDEF(CONFIG_ITRACE, X(inst))                                                \
  IFDEF(CONFIG_MTRACE, X(mem))                                                 \
  IFDEF(CONFIG_FTRACE, X(fun))                                                 \
  IFDEF(CONFIG_DTRACE, X(dev))                                                 \
  IFDEF(CONFIG_ETRACE, X(exc))
#define TRACE_VAR_LIST(name)                                                   \
  Y(char name##_log_file[CONFIG_LOG_ENTRY_LEN])                                \
  Y(char name##_log[CONFIG_RING_LEN][CONFIG_LOG_ENTRY_LEN])                    \
  Y(int name##_log_now = 0)
#define X(name) TRACE_VAR_LIST(name)
#define Y(var) var;
TRACE_TARGET_LIST
#undef Y
#undef X

// Special variables for function tracing
fun_list *funs = NULL;
char fun_mes[512];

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
/*
void init_inst_log_file(const char *log_file) {
#ifdef CONFIG_ITRACE
  inst_log_fp = open_log_with_suffix(log_file, "-inst");
  if (inst_log_fp == NULL)
    inst_log_fp = stdout;
  Log("inst log is written to %s with suffix -inst",
      inst_log_fp == stdout ? "stdout" : log_file);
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
*/
void inst_log_output() {
#ifdef CONFIG_ITRACE
  assert(inst_log_fp);
  for (int i = 0; i < CONFIG_RING_LEN; i++) {
    fprintf(inst_log_fp, "%s", inst_log[(inst_log_now + i) % CONFIG_RING_LEN]);
  }
  fflush(inst_log_fp);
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
  inst_log_output();
  // Auto-generate close logic for each trace type
#define X(name)                                                                \
  IFDEF(                                                                       \
      CONFIG_##name##TRACE, if (name##_log_fp && name##_log_fp != stdout) {    \
        fclose(name##_log_fp);                                                 \
        name##_log_fp = NULL;                                                  \
      })
  // Special handling: convert lowercase names to uppercase for CONFIG macros
  IFDEF(
      CONFIG_ITRACE, if (inst_log_fp && inst_log_fp != stdout) {
        fclose(inst_log_fp);
        inst_log_fp = NULL;
      })
  IFDEF(
      CONFIG_MTRACE, if (mem_log_fp && mem_log_fp != stdout) {
        fclose(mem_log_fp);
        mem_log_fp = NULL;
      })
  IFDEF(
      CONFIG_FTRACE, if (fun_log_fp && fun_log_fp != stdout) {
        fclose(fun_log_fp);
        fun_log_fp = NULL;
      })
  IFDEF(
      CONFIG_DTRACE, if (dev_log_fp && dev_log_fp != stdout) {
        fclose(dev_log_fp);
        dev_log_fp = NULL;
      })
  IFDEF(
      CONFIG_ETRACE, if (exc_log_fp && exc_log_fp != stdout) {
        fclose(exc_log_fp);
        exc_log_fp = NULL;
      })
#undef X
}
#endif