#include "local.h"

#include <errno.h>
#include <stdlib.h>

#include "utils/endian.h"

#if CONFIG_HAS_DEVICE_SPI
static AccessStatus spi_read(void *opaque, uint32_t offset, unsigned len,
                             word_t *data) {
  const uint8_t *bytes = opaque;
  *data = host_read(bytes + offset, len);
  return ACCESS_OK;
}

static AccessStatus spi_write(void *opaque, uint32_t offset, unsigned len,
                              word_t data) {
  uint8_t *bytes = opaque;
  host_write(bytes + offset, len, data);
  const uint32_t control = CONFIG_DEVICE_SPI_CTRL_OFFSET;
  // 写入覆盖 CTRL 起始字节时检查传输请求。
  if (offset <= control && offset + len > control) {
    const word_t value = host_read(bytes + control, 4);
    if ((value & (1u << 8)) != 0) {
      // GO 触发同步空传输，RX 清零并清除 GO 位。
      host_write(bytes + CONFIG_DEVICE_SPI_RX0_OFFSET, 4, 0);
      host_write(bytes + CONFIG_DEVICE_SPI_RX1_OFFSET, 4, 0);
      host_write(bytes + CONFIG_DEVICE_SPI_RX2_OFFSET, 4, 0);
      host_write(bytes + CONFIG_DEVICE_SPI_RX3_OFFSET, 4, 0);
      host_write(bytes + control, 4, value & ~(1u << 8));
    }
  }
  return ACCESS_OK;
}
#endif

int spi_init(uint8_t **bytes, AddressSpace *space, DeviceMode mode) {
#if CONFIG_HAS_DEVICE_SPI
  static const uint64_t offsets[] = {
      CONFIG_DEVICE_SPI_RX0_OFFSET,  CONFIG_DEVICE_SPI_RX1_OFFSET,
      CONFIG_DEVICE_SPI_RX2_OFFSET,  CONFIG_DEVICE_SPI_RX3_OFFSET,
      CONFIG_DEVICE_SPI_CTRL_OFFSET, CONFIG_DEVICE_SPI_DIVIDER_OFFSET,
      CONFIG_DEVICE_SPI_SS_OFFSET,
  };
  for (size_t i = 0; i < sizeof(offsets) / sizeof(offsets[0]); ++i) {
    if (!mmio_offset_fits(CONFIG_DEVICE_SPI_SIZE, offsets[i], 4))
      return EINVAL;
  }
  if (mode == DEVICE_REPLAY) {
    return mmio_map_replay(space, CONFIG_DEVICE_SPI_BASE,
                           CONFIG_DEVICE_SPI_SIZE, bytes);
  }
  *bytes = calloc(1, CONFIG_DEVICE_SPI_SIZE);
  if (*bytes == NULL)
    return ENOMEM;
  return mmio_map(space, CONFIG_DEVICE_SPI_BASE, CONFIG_DEVICE_SPI_SIZE,
                  MEM_READ | MEM_WRITE, spi_read, spi_write, *bytes);
#else
  (void)bytes;
  (void)space;
  (void)mode;
  return 0;
#endif
}
