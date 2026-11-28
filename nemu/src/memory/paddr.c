#include "memory/paddr.h"

#include <errno.h>

static const AddressRegion *find_region(const AddressSpace *space,
                                        uint64_t addr) {
  for (size_t i = 0; i < space->count; ++i) {
    const AddressRegion *region = &space->regions[i];
    if (addr >= region->base && addr - region->base < region->size) {
      return region;
    }
  }
  return NULL;
}

int paddr_map(AddressSpace *space, uint64_t base, uint64_t size,
              unsigned permissions, RegionKind kind, MapRead read,
              MapWrite write, void *opaque) {
  const unsigned valid = MEM_READ | MEM_WRITE | MEM_EXECUTE;
  if (opaque == NULL || permissions == 0 || (permissions & ~valid) != 0 ||
      base > UINT32_MAX || size == 0 || size > UINT32_MAX ||
      base + size > (uint64_t)UINT32_MAX + 1 ||
      ((permissions & (MEM_READ | MEM_EXECUTE)) && read == NULL) ||
      ((permissions & MEM_WRITE) && write == NULL) ||
      space->count == ADDRESS_REGION_COUNT) {
    return EINVAL;
  }

  // 半开区间允许相邻映射，64 位端点可表示 32 位地址空间的末尾。
  const uint64_t end = base + size;
  for (size_t i = 0; i < space->count; ++i) {
    const AddressRegion *region = &space->regions[i];
    const uint64_t other_end = (uint64_t)region->base + region->size;
    if (base < other_end && region->base < end)
      return EINVAL;
  }
  space->regions[space->count++] = (AddressRegion){
      .base = (paddr_t)base,
      .size = (uint32_t)size,
      .permissions = permissions,
      .kind = kind,
      .read = read,
      .write = write,
      .opaque = opaque,
  };
  return 0;
}

static AccessStatus resolve(const AddressSpace *space, paddr_t addr,
                            unsigned len, MemPermission permission,
                            const AddressRegion **out) {
  // CPU 访问按宽度、映射、跨界、权限的顺序检查。
  if (!paddr_valid_width(len))
    return ACCESS_INVALID_SIZE;
  const AddressRegion *region = find_region(space, addr);
  if (region == NULL)
    return ACCESS_UNMAPPED;
  if ((uint64_t)addr - region->base + len > region->size) {
    return ACCESS_CROSS_BOUNDARY;
  }
  if (!(region->permissions & permission))
    return ACCESS_PERMISSION_DENIED;
  *out = region;
  return ACCESS_OK;
}

AccessStatus paddr_read(AddressSpace *space, paddr_t addr, unsigned len,
                        MemPermission permission, word_t *data,
                        RegionKind *kind) {
  if (data == NULL || kind == NULL)
    return ACCESS_DEVICE_REJECTED;
  if (permission != MEM_READ && permission != MEM_EXECUTE) {
    return ACCESS_PERMISSION_DENIED;
  }
  const AddressRegion *region;
  AccessStatus status = resolve(space, addr, len, permission, &region);
  if (status != ACCESS_OK)
    return status;
  *kind = region->kind;
  return region->read(region->opaque, addr - region->base, len, data);
}

AccessStatus paddr_write(AddressSpace *space, paddr_t addr, unsigned len,
                         word_t data, RegionKind *kind) {
  if (kind == NULL)
    return ACCESS_DEVICE_REJECTED;
  const AddressRegion *region;
  AccessStatus status = resolve(space, addr, len, MEM_WRITE, &region);
  if (status != ACCESS_OK)
    return status;
  *kind = region->kind;
  return region->write(region->opaque, addr - region->base, len, data);
}

bool paddr_valid(const AddressSpace *space, paddr_t addr, unsigned len,
                 MemPermission permission) {
  const AddressRegion *region;
  return resolve(space, addr, len, permission, &region) == ACCESS_OK;
}

const AddressRegion *paddr_find_range(const AddressSpace *space, uint64_t addr,
                                      size_t size) {
  if (size == 0 || addr > UINT32_MAX)
    return NULL;
  const AddressRegion *region = find_region(space, addr);
  // 用减法判断整个范围是否落在同一区域，避免地址加长度溢出。
  if (region == NULL || size > region->size ||
      addr - region->base > region->size - size) {
    return NULL;
  }
  return region;
}
