#include <device/map.h>

IOMap *sdram_map = NULL;
static uint8_t *sdram_base = NULL;

static void sdram_io_handler(uint32_t offset, int len, bool is_write) {}

void init_sdram() {
  sdram_base = new_space(CONFIG_SDRAM_SIZE);
  memset(sdram_base, rand(), CONFIG_SDRAM_SIZE);
  sdram_map = add_mmio_map("sdram", CONFIG_SDRAM_BASE, sdram_base,
                           CONFIG_SDRAM_SIZE, sdram_io_handler, true);
}
