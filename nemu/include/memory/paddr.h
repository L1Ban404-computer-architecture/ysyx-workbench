#ifndef NEMU_MEMORY_PADDR_H
#define NEMU_MEMORY_PADDR_H

#include "arch/platform.h"
#include "common.h"

typedef enum {
  MEM_READ = 1u << 0,
  MEM_WRITE = 1u << 1,
  MEM_EXECUTE = 1u << 2,
} MemPermission;

typedef enum {
  REGION_MEMORY,
  REGION_MMIO,
} RegionKind;

typedef enum {
  ACCESS_OK,
  ACCESS_INVALID_SIZE,
  ACCESS_UNMAPPED,
  ACCESS_CROSS_BOUNDARY,
  ACCESS_PERMISSION_DENIED,
  ACCESS_DEVICE_REJECTED,
} AccessStatus;

typedef AccessStatus (*MapRead)(void *opaque, uint32_t offset, unsigned len,
                                word_t *data);
typedef AccessStatus (*MapWrite)(void *opaque, uint32_t offset, unsigned len,
                                 word_t data);

typedef struct {
  paddr_t base;
  uint32_t size;
  unsigned permissions;
  RegionKind kind;
  MapRead read;
  MapWrite write;
  void *opaque;
} AddressRegion;

typedef struct AddressSpace {
  AddressRegion regions[ADDRESS_REGION_COUNT];
  size_t count;
} AddressSpace;

static inline bool paddr_valid_width(unsigned len) {
  return len == 1 || len == 2 || len == 4;
}

int paddr_map(AddressSpace *space, uint64_t base, uint64_t size,
              unsigned permissions, RegionKind kind, MapRead read,
              MapWrite write, void *opaque);
AccessStatus paddr_read(AddressSpace *space, paddr_t addr, unsigned len,
                        MemPermission permission, word_t *data, RegionKind *kind);
AccessStatus paddr_write(AddressSpace *space, paddr_t addr, unsigned len,
                         word_t data, RegionKind *kind);
bool paddr_valid(const AddressSpace *space, paddr_t addr, unsigned len,
                 MemPermission permission);

// 宿主侧批量访问使用区域本身，不调用后端。
const AddressRegion *paddr_find_range(const AddressSpace *space, uint64_t addr,
                                      size_t size);

#endif
