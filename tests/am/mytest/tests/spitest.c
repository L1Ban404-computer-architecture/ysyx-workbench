#include "trap.h"

#define CONFIG_DEVICE_SPI_BASE 0x10001000
#define CONFIG_DEVICE_SPI_SIZE 0x00001000
#define CONFIG_DEVICE_SPI_RX0_OFFSET 0x00
#define CONFIG_DEVICE_SPI_TX0_OFFSET 0x00
#define CONFIG_DEVICE_SPI_RX1_OFFSET 0x04
#define CONFIG_DEVICE_SPI_TX1_OFFSET 0x04
#define CONFIG_DEVICE_SPI_RX2_OFFSET 0x08
#define CONFIG_DEVICE_SPI_TX2_OFFSET 0x08
#define CONFIG_DEVICE_SPI_RX3_OFFSET 0x0c
#define CONFIG_DEVICE_SPI_TX3_OFFSET 0x0c
#define CONFIG_DEVICE_SPI_CTRL_OFFSET 0x10
#define CONFIG_DEVICE_SPI_DIVIDER_OFFSET 0x14
#define CONFIG_DEVICE_SPI_SS_OFFSET 0x18

enum { BYTE, HALF, WORD };

#define SPI_DIVIDER_VALUE 100u
#define SPI_CTRL_VALUE 0x2b10u
#define GO_BSY_STRB (1u << 8)

#define SPI_ADDR(reg) \
  (CONFIG_DEVICE_SPI_BASE + CONFIG_DEVICE_SPI_##reg##_OFFSET)

#define SPI_WRITE(reg, size, data) do { \
  if ((size) == BYTE) *(volatile uint8_t *)SPI_ADDR(reg) = (uint8_t)(data); \
  else if ((size) == HALF) *(volatile uint16_t *)SPI_ADDR(reg) = (uint16_t)(data); \
  else *(volatile uint32_t *)SPI_ADDR(reg) = (uint32_t)(data); \
} while (0)

#define SPI_READ(reg, size) \
  ((size) == BYTE ? *(volatile uint8_t *)SPI_ADDR(reg) : \
   (size) == HALF ? *(volatile uint16_t *)SPI_ADDR(reg) : \
                    *(volatile uint32_t *)SPI_ADDR(reg))

uint8_t test_data[] = {0xDE, 0xAD, 0xBE, 0xEF, 0xCA, 0xFE, 0xBA, 0xBE};
uint8_t expected_data[] = {0x7B, 0xB5, 0x7D, 0xF7, 0x53, 0x7F, 0x5D, 0x7D};

int main(void) {
  SPI_WRITE(DIVIDER, HALF, SPI_DIVIDER_VALUE);
  SPI_WRITE(SS, BYTE, 1u << 7);
  for (int i = 0; i < 8; i++) {
    SPI_WRITE(TX0, BYTE, test_data[i]);
    SPI_WRITE(CTRL, HALF, SPI_CTRL_VALUE);
    while (SPI_READ(CTRL, HALF) & GO_BSY_STRB) {
    }
    // printf("0x%08x\n", SPI_READ(RX0, HALF) >> 8);
    check((uint8_t)(SPI_READ(RX0, HALF) >> 8) == expected_data[i]);
  }
  return 0;
}
