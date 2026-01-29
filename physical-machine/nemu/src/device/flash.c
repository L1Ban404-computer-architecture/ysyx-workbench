#include <device/map.h>

IOMap *flash_map = NULL;
static uint8_t *flash_base = NULL;

static void flash_io_handler(uint32_t offset, int len, bool is_write) {
  assert(!is_write);
}

void init_flash() {
  flash_base = new_space(CONFIG_FLASH_SIZE);
  flash_map = add_mmio_map("flash", CONFIG_FLASH_BASE, flash_base,
                           CONFIG_FLASH_SIZE, flash_io_handler, true);
}
