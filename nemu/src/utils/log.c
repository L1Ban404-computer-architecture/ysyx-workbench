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

#include <common.h>
#include <cpu/decode.h>
#include <log.h>
#include <stdio.h>

extern uint64_t g_nr_guest_inst;

#ifndef CONFIG_TARGET_AM
FILE *log_fp = NULL;
FILE *mem_log_fp = NULL;
FILE *ring_log_fp = NULL;
FILE *fun_log_fp = NULL;
char ring_log[32][256];
int ring_log_now = 0;
fun_list *funs = NULL;
char fun_mes[512];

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
  ring_log_fp = stdout;
  char ring_log_file[256];
  if (log_file != NULL) {
    char *dot = strrchr(log_file, '.');
    if (dot != NULL) {
      int prefix_len = dot - log_file;
      strncpy(ring_log_file, log_file, prefix_len);
      ring_log_file[prefix_len] = '\0';
      strcat(ring_log_file, "-ring");
      strcat(ring_log_file, dot);
      FILE *fp = fopen(ring_log_file, "w");
      Assert(fp, "Can not open '%s'", ring_log_file);
      ring_log_fp = fp;
    }
  }
  Log("Ring log is written to %s", log_file ? ring_log_file : "stdout");
}

void init_mem_log_file(const char *log_file) {
  mem_log_fp = stdout;
  char mem_log_file[256];
  if (log_file != NULL) {
    char *dot = strrchr(log_file, '.');
    if (dot != NULL) {
      int prefix_len = dot - log_file;
      strncpy(mem_log_file, log_file, prefix_len);
      mem_log_file[prefix_len] = '\0';
      strcat(mem_log_file, "-mem");
      strcat(mem_log_file, dot);
      FILE *fp = fopen(mem_log_file, "w");
      Assert(fp, "Can not open '%s'", mem_log_file);
      mem_log_fp = fp;
    }
  }
  Log("Memory log is written to %s", log_file ? mem_log_file : "stdout");
}

void init_fun_log_file(const char *log_file, const char *elf_file) {
#ifdef CONFIG_FTRACE
  fun_log_fp = stdout;
  char fun_log_file[256];
  if (log_file != NULL) {
    char *dot = strrchr(log_file, '.');
    if (dot != NULL) {
      int prefix_len = dot - log_file;
      strncpy(fun_log_file, log_file, prefix_len);
      fun_log_file[prefix_len] = '\0';
      strcat(fun_log_file, "-fun");
      strcat(fun_log_file, dot);
      FILE *fp = fopen(fun_log_file, "w");
      Assert(fp, "Can not open '%s'", fun_log_file);
      fun_log_fp = fp;
    }
  }
  funs = elf_decode(elf_file);
  Log("Memory log is written to %s", log_file ? fun_log_file : "stdout");
#endif
}

void ring_log_output() {
  if (ring_log_fp != NULL) {
    int i;
    for (i = 1; i <= 32; i++) {
      fprintf(ring_log_fp, "%s", ring_log[(ring_log_now + i) % 32]);
    }
    fflush(ring_log_fp);
    if (ring_log_fp != stdout) {
      fclose(ring_log_fp);
      ring_log_fp = NULL;
    }
  }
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

bool fun_log_enable() { return MUXDEF(CONFIG_MTRACE, true, false); }

bool mem_log_enable() { return MUXDEF(CONFIG_MTRACE, true, false); }
#endif
