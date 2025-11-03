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
  int state;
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

#define ANSI_FG_BLACK "\33[1;30m"
#define ANSI_FG_RED "\33[1;31m"
#define ANSI_FG_GREEN "\33[1;32m"
#define ANSI_FG_YELLOW "\33[1;33m"
#define ANSI_FG_BLUE "\33[1;34m"
#define ANSI_FG_MAGENTA "\33[1;35m"
#define ANSI_FG_CYAN "\33[1;36m"
#define ANSI_FG_WHITE "\33[1;37m"
#define ANSI_BG_BLACK "\33[1;40m"
#define ANSI_BG_RED "\33[1;41m"
#define ANSI_BG_GREEN "\33[1;42m"
#define ANSI_BG_YELLOW "\33[1;43m"
#define ANSI_BG_BLUE "\33[1;44m"
#define ANSI_BG_MAGENTA "\33[1;45m"
#define ANSI_BG_CYAN "\33[1;46m"
#define ANSI_BG_WHITE "\33[1;47m"
#define ANSI_NONE "\33[0m"

#define ANSI_FMT(str, fmt) fmt str ANSI_NONE

#define log_write(...)                                                         \
  IFDEF(                                                                       \
      CONFIG_TARGET_NATIVE_ELF, do {                                           \
        extern FILE *log_fp;                                                   \
        extern bool log_enable();                                              \
        if (log_enable() && log_fp != NULL) {                                  \
          fprintf(log_fp, __VA_ARGS__);                                        \
          fflush(log_fp);                                                      \
        }                                                                      \
      } while (0))

#define Memlog_write(...)                                                      \
  IFDEF(                                                                       \
      CONFIG_TARGET_NATIVE_ELF, do {                                           \
        extern FILE *mem_log_fp;                                               \
        extern bool mem_log_enable();                                          \
        if (mem_log_enable() && mem_log_fp != NULL) {                          \
          fprintf(mem_log_fp, __VA_ARGS__);                                    \
          fflush(mem_log_fp);                                                  \
        }                                                                      \
      } while (0))

#define Devlog_write(...)                                                      \
  IFDEF(                                                                       \
      CONFIG_TARGET_NATIVE_ELF, do {                                           \
        extern FILE *dev_log_fp;                                               \
        extern bool dev_log_enable();                                          \
        if (dev_log_enable() && dev_log_fp != NULL) {                          \
          fprintf(dev_log_fp, __VA_ARGS__);                                    \
          fflush(dev_log_fp);                                                  \
        }                                                                      \
      } while (0))

#define inst_log_write(...)                                                    \
  IFDEF(                                                                       \
      CONFIG_TARGET_NATIVE_ELF, do {                                           \
        extern char inst_log[CONFIG_RING_LEN][CONFIG_LOG_ENTRY_LEN];           \
        extern int inst_log_now;                                               \
        extern bool log_enable();                                              \
        if (log_enable() && inst_log != NULL) {                                \
          snprintf(inst_log[inst_log_now], CONFIG_LOG_ENTRY_LEN - 1,           \
                   __VA_ARGS__);                                               \
          inst_log_now = (inst_log_now + 1) % CONFIG_RING_LEN;                 \
        }                                                                      \
      } while (0))

#define _ring_log_write(target, ...)                                           \
  IFDEF(                                                                       \
      CONFIG_TARGET_NATIVE_ELF, do {                                           \
        extern char target##_log[CONFIG_RING_LEN][CONFIG_LOG_ENTRY_LEN];       \
        extern int target##_log_now;                                           \
        extern bool target##_log_enable();                                     \
        if (target##_log_enable() && target##_log != NULL) {                   \
          snprintf(target##_log[target##_log_now], CONFIG_LOG_ENTRY_LEN - 1,   \
                   __VA_ARGS__);                                               \
          target##_log_now = (target##_log_now + 1) % CONFIG_RING_LEN;         \
        }                                                                      \
      } while (0))

#define inst_ring_log_write(...) _ring_log_write(inst, __VA_ARGS__)
#define mem_ring_log_write(...) _ring_log_write(mem, __VA_ARGS__)
#define dev_ring_log_write(...) _ring_log_write(dev, __VA_ARGS__)
#define fun_ring_log_write(...) _ring_log_write(fun, __VA_ARGS__)
#define exc_ring_log_write(...) _ring_log_write(exc, __VA_ARGS__)

#define fun_log_write(dnpc, type)                                              \
  IFDEF(                                                                       \
      CONFIG_TARGET_NATIVE_ELF, do {                                           \
        extern FILE *fun_log_fp;                                               \
        extern char fun_mes[256];                                              \
        extern bool fun_log_enable();                                          \
        if (fun_log_enable() && fun_log_fp != NULL) {                          \
          get_fun_mes((dnpc), (type));                                         \
          fprintf(fun_log_fp, "%s", fun_mes);                                  \
          fflush(fun_log_fp);                                                  \
        }                                                                      \
      } while (0))

#define _Log(...)                                                              \
  do {                                                                         \
    printf(__VA_ARGS__);                                                       \
    log_write(__VA_ARGS__);                                                    \
  } while (0)

#endif
