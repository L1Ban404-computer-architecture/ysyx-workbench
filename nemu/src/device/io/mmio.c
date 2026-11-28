#include "mmio.h"

int mmio_map(AddressSpace *space, uint64_t base, uint64_t size,
             unsigned permissions, MapRead read, MapWrite write, void *opaque) {
  return paddr_map(space, base, size, permissions, REGION_MMIO, read, write,
                   opaque);
}

// 占位窗口只保留总线地址，回放时不接触宿主设备。
static AccessStatus replay_read(void *opaque, uint32_t offset, unsigned len,
                                word_t *data) {
  (void)opaque;
  (void)offset;
  (void)len;
  *data = 0;
  return ACCESS_OK;
}

static AccessStatus replay_write(void *opaque, uint32_t offset, unsigned len,
                                 word_t data) {
  (void)opaque;
  (void)offset;
  (void)len;
  (void)data;
  return ACCESS_OK;
}

int mmio_map_replay(AddressSpace *space, uint64_t base, uint64_t size,
                    void *opaque) {
  return mmio_map(space, base, size, MEM_READ | MEM_WRITE, replay_read,
                  replay_write, opaque);
}
