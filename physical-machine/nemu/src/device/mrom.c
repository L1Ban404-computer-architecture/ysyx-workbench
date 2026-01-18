#include <device/map.h>

IOMap *mrom_map = NULL;
static uint8_t *mrom_base = NULL;

static void mrom_io_handler(uint32_t offset, int len, bool is_write) {
  assert(!is_write);
}

void init_mrom() {
  mrom_base = new_space(CONFIG_MROM_SIZE);
  assert(0);
  mrom_map = add_mmio_map("mrom", CONFIG_MROM_BASE, mrom_base, CONFIG_MROM_SIZE,
                          mrom_io_handler);
}
