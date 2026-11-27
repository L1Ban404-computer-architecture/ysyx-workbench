#ifndef NEMU_DEVICE_MMIO_H
#define NEMU_DEVICE_MMIO_H

#include "memory/paddr.h"

int mmio_map(AddressSpace *space, uint64_t base, uint64_t size,
             unsigned permissions, MapRead read, MapWrite write, void *opaque);
int mmio_map_replay(AddressSpace *space, uint64_t base, uint64_t size, void *opaque);

static inline bool mmio_offset_fits(uint64_t size, uint64_t offset, uint64_t len) {
  return len != 0 && offset <= size && len <= size - offset;
}

static inline bool mmio_ranges_overlap(uint64_t lhs, uint64_t lhs_size,
                                       uint64_t rhs, uint64_t rhs_size) {
  return lhs < rhs + rhs_size && rhs < lhs + lhs_size;
}

static inline bool mmio_register_byte(uint32_t offset, uint32_t reg) {
  return offset >= reg && offset - reg < sizeof(word_t);
}

#endif
