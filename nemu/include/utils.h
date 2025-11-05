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

#ifndef __UTILS_H__
#define __UTILS_H__

#include <common.h>

#ifdef __cplusplus
extern "C" {
#endif

// ----------- state -----------

enum { NEMU_RUNNING, NEMU_STOP, NEMU_END, NEMU_ABORT, NEMU_QUIT };

typedef struct {
  volatile int state;
  vaddr_t halt_pc;
  uint32_t halt_ret;
} NEMUState;

extern NEMUState nemu_state;

// ----------- timer -----------

uint64_t get_time();

#ifdef __cplusplus
}
#endif

// ----------- log -----------
enum {
  IFDEF(CONFIG_ITRACE, INST_LOG, ) IFDEF(CONFIG_MTRACE, MEM_LOG, )
      IFDEF(CONFIG_FTRACE, FUN_LOG, ) IFDEF(CONFIG_DTRACE, DEV_LOG, )
          IFDEF(CONFIG_ETRACE, EXC_LOG, ) NR_LOG
};

typedef struct fun_list {
  char name[128];
  int pc;
  int size;
  struct fun_list *next;
} fun_list;

typedef struct ring_log_file {
  int buf_head;
  char name[CONFIG_LOG_ENTRY_LEN];
  char log[CONFIG_RING_LEN][CONFIG_LOG_ENTRY_LEN];
} ring_log_file;

fun_list *elf_decode(const char *elfname);
void print_fun(fun_list *head);
void free_fun(fun_list *head);

// Log write function - writes formatted output to log file
void log_write(const char *format, ...);
void ring_log_write(int target, const char *format, ...);

#define _Log(...)                                                              \
  do {                                                                         \
    printf(__VA_ARGS__);                                                       \
    log_write(__VA_ARGS__);                                                    \
  } while (0)

void file_name_extend(char *extend_name, const char *base_name,
                      const char *suffix);
#endif
