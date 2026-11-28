#include "storage.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "utils/endian.h"

typedef struct {
  uint64_t base;
  uint64_t size;
  unsigned permissions;
} MemoryRegionConfig;

#define MEMORY_REGION(name)                                                    \
  {                                                                            \
    .base = CONFIG_MEMORY_##name##_BASE, .size = CONFIG_MEMORY_##name##_SIZE,  \
    .permissions = (CONFIG_MEMORY_##name##_READABLE ? MEM_READ : 0) |          \
                   (CONFIG_MEMORY_##name##_WRITABLE ? MEM_WRITE : 0) |         \
                   (CONFIG_MEMORY_##name##_EXECUTABLE ? MEM_EXECUTE : 0),      \
  }

// 表中只包含当前平台启用的存储区域。
static const MemoryRegionConfig memory_regions[] = {
#if CONFIG_HAS_MEMORY_RAM
    MEMORY_REGION(RAM),
#endif
#if CONFIG_HAS_MEMORY_SRAM
    MEMORY_REGION(SRAM),
#endif
#if CONFIG_HAS_MEMORY_MROM
    MEMORY_REGION(MROM),
#endif
#if CONFIG_HAS_MEMORY_FLASH
    MEMORY_REGION(FLASH),
#endif
#if CONFIG_HAS_MEMORY_PSRAM
    MEMORY_REGION(PSRAM),
#endif
#if CONFIG_HAS_MEMORY_SDRAM
    MEMORY_REGION(SDRAM),
#endif
};
#undef MEMORY_REGION

_Static_assert(sizeof(memory_regions) / sizeof(memory_regions[0]) ==
                   MEMORY_REGION_COUNT,
               "platform memory region count");

static AccessStatus pmem_read(void *opaque, uint32_t offset, unsigned len,
                              word_t *data) {
  const uint8_t *bytes = opaque;
  *data = host_read(bytes + offset, len);
  return ACCESS_OK;
}

static AccessStatus pmem_write(void *opaque, uint32_t offset, unsigned len,
                               word_t data) {
  uint8_t *bytes = opaque;
  host_write(bytes + offset, len, data);
  return ACCESS_OK;
}

int storage_init(Storage *storage, AddressSpace *space) {
  for (size_t i = 0; i < MEMORY_REGION_COUNT; ++i) {
    const MemoryRegionConfig *region = &memory_regions[i];
    if (region->size == 0 || region->size > SIZE_MAX)
      return EINVAL;

    uint8_t *bytes = calloc(1, (size_t)region->size);
    if (bytes == NULL)
      return ENOMEM;
    // 先记下缓冲区。注册失败时，销毁路径也能释放它。
    storage->buffers[i] = bytes;
    int rc = paddr_map(space, region->base, region->size, region->permissions,
                       REGION_MEMORY, pmem_read, pmem_write, bytes);
    if (rc != 0)
      return rc;
  }
  return paddr_valid(space, CONFIG_RESET_VECTOR, 4, MEM_EXECUTE) ? 0 : EINVAL;
}

void storage_destroy(Storage *storage) {
  for (size_t i = MEMORY_REGION_COUNT; i > 0; --i) {
    free(storage->buffers[i - 1]);
  }
}

int storage_load_initial_image(const AddressSpace *space, const void *image,
                               size_t size) {
  if (size > CONFIG_IMAGE_MAX_SIZE)
    return EFBIG;
  if (image == NULL && size != 0)
    return EINVAL;
  const AddressRegion *region =
      paddr_find_range(space, CONFIG_IMAGE_LOAD_BASE, size == 0 ? 1 : size);
  if (region == NULL || region->kind != REGION_MEMORY)
    return EFAULT;

  // 装载由宿主完成，访客对 Flash 的只读权限不限制此步骤。
  if (size != 0) {
    uint8_t *bytes = region->opaque;
    memcpy(bytes + (CONFIG_IMAGE_LOAD_BASE - region->base), image, size);
  }
  return 0;
}

int storage_debug_read(const AddressSpace *space, uint64_t addr, void *buffer,
                       size_t size) {
  if (buffer == NULL && size != 0)
    return EINVAL;
  if (size == 0)
    return 0;
  const AddressRegion *region = paddr_find_range(space, addr, size);
  if (region == NULL || region->kind != REGION_MEMORY)
    return EFAULT;
  const uint8_t *bytes = region->opaque;
  memcpy(buffer, bytes + (addr - region->base), size);
  return 0;
}

int storage_replay_write(const AddressSpace *space, paddr_t addr, unsigned len,
                         word_t data) {
  if (!paddr_valid_width(len))
    return EINVAL;
  const AddressRegion *region = paddr_find_range(space, addr, len);
  if (region == NULL)
    return EINVAL;
  // 参考模型确认窗口存在即可，回放不重复设备副作用。
  if (region->kind == REGION_MMIO)
    return 0;
  if (!(region->permissions & MEM_WRITE))
    return EINVAL;
  uint8_t *bytes = region->opaque;
  host_write(bytes + (addr - region->base), len, data);
  return 0;
}
