#include "local.h"

#include <errno.h>
#include <stdlib.h>

#if CONFIG_HAS_DEVICE_GPIO
// LED 和数码管保存写入值，拨码开关读零并忽略写入。
static AccessStatus gpio_read(void *opaque, uint32_t offset, unsigned len,
                              word_t *data) {
  const uint8_t *bytes = opaque;
  *data = 0;
  for (unsigned i = 0; i < len; ++i) {
    const uint32_t current = offset + i;
    if (!mmio_register_byte(current, CONFIG_DEVICE_GPIO_SWITCH_OFFSET)) {
      *data |= (word_t)bytes[current] << (8 * i);
    }
  }
  return ACCESS_OK;
}

static AccessStatus gpio_write(void *opaque, uint32_t offset, unsigned len,
                               word_t data) {
  uint8_t *bytes = opaque;
  for (unsigned i = 0; i < len; ++i) {
    if (!mmio_register_byte(offset + i, CONFIG_DEVICE_GPIO_SWITCH_OFFSET)) {
      bytes[offset + i] = (uint8_t)(data >> (8 * i));
    }
  }
  return ACCESS_OK;
}
#endif

int gpio_init(uint8_t **bytes, AddressSpace *space, DeviceMode mode) {
#if CONFIG_HAS_DEVICE_GPIO
  static const uint64_t offsets[] = {
      CONFIG_DEVICE_GPIO_LED_OFFSET,
      CONFIG_DEVICE_GPIO_SWITCH_OFFSET,
      CONFIG_DEVICE_GPIO_SEG_OFFSET,
  };
  for (size_t i = 0; i < sizeof(offsets) / sizeof(offsets[0]); ++i) {
    if (!mmio_offset_fits(CONFIG_DEVICE_GPIO_SIZE, offsets[i], 4))
      return EINVAL;
  }
  if (mode == DEVICE_REPLAY) {
    return mmio_map_replay(space, CONFIG_DEVICE_GPIO_BASE,
                           CONFIG_DEVICE_GPIO_SIZE, bytes);
  }
  *bytes = calloc(1, CONFIG_DEVICE_GPIO_SIZE);
  if (*bytes == NULL)
    return ENOMEM;
  return mmio_map(space, CONFIG_DEVICE_GPIO_BASE, CONFIG_DEVICE_GPIO_SIZE,
                  MEM_READ | MEM_WRITE, gpio_read, gpio_write, *bytes);
#else
  (void)bytes;
  (void)space;
  (void)mode;
  return 0;
#endif
}
