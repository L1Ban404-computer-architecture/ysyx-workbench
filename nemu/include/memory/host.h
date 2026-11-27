#ifndef NEMU_MEMORY_HOST_H
#define NEMU_MEMORY_HOST_H

#include "common.h"

// 调用方已检查范围。逐字节访问使端序与对齐独立于宿主。
static inline word_t host_read(const uint8_t *bytes, unsigned len) {
  word_t data = 0;
  for (unsigned i = 0; i < len; ++i) {
    data |= (word_t)bytes[i] << (8 * i);
  }
  return data;
}

static inline void host_write(uint8_t *bytes, unsigned len, word_t data) {
  for (unsigned i = 0; i < len; ++i) {
    bytes[i] = (uint8_t)(data >> (8 * i));
  }
}

#endif
