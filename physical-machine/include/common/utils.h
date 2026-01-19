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
// ----------- timer -----------

uint64_t get_time();

// ----------- log -----------

void log_write(const char *format, ...);
#define _Log(...)                                                              \
  do {                                                                         \
    printf(__VA_ARGS__);                                                       \
    log_write(__VA_ARGS__);                                                    \
    IFDEF(CONFIG_TARGET_NATIVE_ELF, log_write(__VA_ARGS__));                   \
  } while (0)

#ifdef __cplusplus
}
#endif

#endif