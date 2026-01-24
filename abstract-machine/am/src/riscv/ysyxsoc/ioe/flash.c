#include "../npc.h"
#include <am.h>
#include <assert.h>
#include <stdint.h>

#define CTRL 0b0010111100010000
#define SS 0b00000001

#define DIVIDER_OFFSET 0x14
#define SS_OFFSET 0x18
#define CTRL_OFFSET 0x10

void __am_flash_config(AM_FLASH_CONFIG_T *cfg) {
  // configure SPI for flash
  outw(SPI_ADDR + DIVIDER_OFFSET, cfg->divider);
  outb(SPI_ADDR + SS_OFFSET, cfg->ss);
};

void __am_flash_res(AM_FLASH_RES_T *rx) {
  // read
  while ((inw(SPI_ADDR + CTRL_OFFSET) & 0x0100) != 0)
    ;
  rx->data = inl(SPI_ADDR + 0x04);
}

void __am_flash_req(AM_FLASH_REQ_T *tx) {
  uint32_t inst = (0x03 << 24) | (tx->addr & 0xFFFFFF);
  // write command
  outl(SPI_ADDR + 0x00, inst);
  outl(SPI_ADDR + 0x04, 0);
  outw(SPI_ADDR + CTRL_OFFSET, CTRL);
};
