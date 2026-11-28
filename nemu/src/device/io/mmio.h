#ifndef NEMU_DEVICE_IO_MMIO_H
#define NEMU_DEVICE_IO_MMIO_H

#include "memory/paddr.h"

int mmio_map(AddressSpace *space, uint64_t base, uint64_t size,
             unsigned permissions, MapRead read, MapWrite write, void *opaque);

// 回放窗口的读值固定为零，写入直接成功。
int mmio_map_replay(AddressSpace *space, uint64_t base, uint64_t size,
                    void *opaque);

// 用剩余长度检查范围，避免 offset + len 溢出。
static inline bool mmio_offset_fits(uint64_t size, uint64_t offset,
                                    uint64_t len) {
  return len != 0 && offset <= size && len <= size - offset;
}

// 比较两个已通过范围校验的半开区间。
static inline bool mmio_ranges_overlap(uint64_t lhs, uint64_t lhs_size,
                                       uint64_t rhs, uint64_t rhs_size) {
  return lhs < rhs + rhs_size && rhs < lhs + lhs_size;
}

// 判断给定字节是否落在一个 32 位寄存器内。
static inline bool mmio_register_byte(uint32_t offset, uint32_t reg) {
  return offset >= reg && offset - reg < sizeof(word_t);
}

#endif
