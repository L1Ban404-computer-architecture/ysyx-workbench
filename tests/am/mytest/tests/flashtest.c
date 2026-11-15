#include "trap.h"

typedef uint8_t test_t;

#define FLASH_START (0x30000000)

uint32_t img[] = {
    0x100007b7, 0x04800713, 0x00e78023, 0x04500713, 0x00e78023,
    0x04c00713, 0x00e78023, 0x00e78023, 0x04f00713, 0x00e78023,
    0x00a00713, 0x00e78023, 0x00008067,
};

int main() {
  for (int32_t addr = FLASH_START; addr < FLASH_START + sizeof(img);
       addr += sizeof(test_t)) {
    test_t data = *(volatile test_t *)addr;
    if (data != ((test_t *)img)[(addr - FLASH_START) / sizeof(test_t)]) {
      return 1;
    }
  }
  return 0;
}
