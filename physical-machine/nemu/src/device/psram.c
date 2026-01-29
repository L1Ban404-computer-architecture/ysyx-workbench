#include <device/map.h>

IOMap *psram_map = NULL;
static uint8_t *psram_base = NULL;

static void psram_io_handler(uint32_t offset, int len, bool is_write) {}

void init_psram() {
  psram_base = new_space(CONFIG_PSRAM_SIZE);
  memset(psram_base, rand(), CONFIG_PSRAM_SIZE);
  psram_map = add_mmio_map("psram", CONFIG_PSRAM_BASE, psram_base,
                           CONFIG_PSRAM_SIZE, psram_io_handler, true);
}
