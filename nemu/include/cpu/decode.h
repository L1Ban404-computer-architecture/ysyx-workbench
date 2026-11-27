/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#ifndef NEMU_CPU_DECODE_H
#define NEMU_CPU_DECODE_H

#include <stdlib.h>

#include <riscv_sim_api.h>

#include "isa-def.h"

typedef struct Decode {
  vaddr_t pc;
  vaddr_t snpc;
  vaddr_t dnpc;
  ISADecodeInfo isa;
  struct {
    bool valid;
    word_t cause;
    word_t tval;
  } exception;
  rv_sim_retire_trace_t retire;
} Decode;

// Adapted from the upstream binary pattern decoder. Its literal inputs let
// the compiler fold the scan into a mask comparison.
__attribute__((always_inline))
static inline void pattern_decode(const char *str, size_t len,
    uint64_t *key, uint64_t *mask, uint64_t *shift) {
  uint64_t pattern_key = 0, pattern_mask = 0, pattern_shift = 0;
#define PATTERN_STEP(i) \
  if ((i) >= len) goto finish; \
  else { \
    char c = str[i]; \
    if (c != ' ') { \
      if (c != '0' && c != '1' && c != '?') abort(); \
      pattern_key  = (pattern_key  << 1) | (c == '1' ? 1 : 0); \
      pattern_mask = (pattern_mask << 1) | (c == '?' ? 0 : 1); \
      pattern_shift = (c == '?' ? pattern_shift + 1 : 0); \
    } \
  }

#define PATTERN_STEP2(i)  PATTERN_STEP(i);   PATTERN_STEP((i) + 1)
#define PATTERN_STEP4(i)  PATTERN_STEP2(i);  PATTERN_STEP2((i) + 2)
#define PATTERN_STEP8(i)  PATTERN_STEP4(i);  PATTERN_STEP4((i) + 4)
#define PATTERN_STEP16(i) PATTERN_STEP8(i);  PATTERN_STEP8((i) + 8)
#define PATTERN_STEP32(i) PATTERN_STEP16(i); PATTERN_STEP16((i) + 16)
#define PATTERN_STEP64(i) PATTERN_STEP32(i); PATTERN_STEP32((i) + 32)
  PATTERN_STEP64(0);
  abort();
#undef PATTERN_STEP64
#undef PATTERN_STEP32
#undef PATTERN_STEP16
#undef PATTERN_STEP8
#undef PATTERN_STEP4
#undef PATTERN_STEP2
#undef PATTERN_STEP
finish:
  *key = pattern_key >> pattern_shift;
  *mask = pattern_mask >> pattern_shift;
  *shift = pattern_shift;
}

#endif
