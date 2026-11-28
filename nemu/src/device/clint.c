#include "local.h"

#include <errno.h>

#if CONFIG_HAS_DEVICE_CLINT
static AccessStatus clint_read(void *opaque, uint32_t offset, unsigned len,
                               word_t *data) {
  const Clint *clint = opaque;
  // mtime 按低、高两个 32 位字读取。REF 中计数保持为零。
  if (len != sizeof(uint32_t))
    return ACCESS_DEVICE_REJECTED;
  if (offset == CONFIG_DEVICE_CLINT_MTIME_OFFSET) {
    *data = (word_t)clint->mtime;
    return ACCESS_OK;
  }
  if (offset == CONFIG_DEVICE_CLINT_MTIME_OFFSET + sizeof(uint32_t)) {
    *data = (word_t)(clint->mtime >> 32);
    return ACCESS_OK;
  }
  return ACCESS_DEVICE_REJECTED;
}
#endif

int clint_init(Clint *clint, AddressSpace *space) {
#if CONFIG_HAS_DEVICE_CLINT
  const uint64_t mtime_addr =
      (uint64_t)CONFIG_DEVICE_CLINT_BASE + CONFIG_DEVICE_CLINT_MTIME_OFFSET;
  if (!mmio_offset_fits(CONFIG_DEVICE_CLINT_SIZE,
                        CONFIG_DEVICE_CLINT_MTIME_OFFSET, sizeof(uint64_t)) ||
      mtime_addr % sizeof(uint32_t) != 0) {
    return EINVAL;
  }
  return mmio_map(space, CONFIG_DEVICE_CLINT_BASE, CONFIG_DEVICE_CLINT_SIZE,
                  MEM_READ, clint_read, NULL, clint);
#else
  (void)clint;
  (void)space;
  return 0;
#endif
}
