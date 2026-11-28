#ifndef NEMU_MEMORY_PADDR_H
#define NEMU_MEMORY_PADDR_H

#include "common.h"
#include "platform/platform.h"

// 取指与数据读取分别检查执行权限和读取权限。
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

// 后端收到的是区域内偏移。opaque 指向由注册方持有的状态。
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

// 普通存储和设备共用一张固定容量的区域表。
typedef struct AddressSpace {
  AddressRegion regions[ADDRESS_REGION_COUNT];
  size_t count;
} AddressSpace;

static inline bool paddr_valid_width(unsigned len) {
  return len == 1 || len == 2 || len == 4;
}

// 注册互不重叠且落在 32 位物理地址空间内的区域。
int paddr_map(AddressSpace *space, uint64_t base, uint64_t size,
              unsigned permissions, RegionKind kind, MapRead read,
              MapWrite write, void *opaque);
// 校验单次访问并调用后端，通过 kind 返回访问的区域类型。
AccessStatus paddr_read(AddressSpace *space, paddr_t addr, unsigned len,
                        MemPermission permission, word_t *data,
                        RegionKind *kind);
AccessStatus paddr_write(AddressSpace *space, paddr_t addr, unsigned len,
                         word_t data, RegionKind *kind);
bool paddr_valid(const AddressSpace *space, paddr_t addr, unsigned len,
                 MemPermission permission);

// 宿主侧批量访问使用区域本身，不调用后端。
const AddressRegion *paddr_find_range(const AddressSpace *space, uint64_t addr,
                                      size_t size);

#endif
