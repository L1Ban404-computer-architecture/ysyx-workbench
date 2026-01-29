#include <device/map.h>
#include <stdbool.h>

IOMap *sram_map = NULL;
static uint8_t *sram_base = NULL;

static void sram_io_handler(uint32_t offset, int len, bool is_write) {}

void init_sram() {
  sram_base = new_space(CONFIG_SRAM_SIZE);
  memset(sram_base, rand(), CONFIG_SRAM_SIZE);
  sram_map = add_mmio_map("sram", CONFIG_SRAM_BASE, sram_base, CONFIG_SRAM_SIZE,
                          sram_io_handler,true);
}
