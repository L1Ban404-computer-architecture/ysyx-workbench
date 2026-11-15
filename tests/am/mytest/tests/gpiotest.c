#include "trap.h"
#include <runner.h>

#if !CONFIG_HAS_DEVICE_GPIO
#error "gpiotest requires a runner platform with GPIO"
#endif

#define GPIO_REG(offset) \
  ((uintptr_t)CONFIG_DEVICE_GPIO_BASE + (uintptr_t)(offset))

#define GPIO_LED_REG    GPIO_REG(CONFIG_DEVICE_GPIO_LED_OFFSET)
#define GPIO_SWITCH_REG GPIO_REG(CONFIG_DEVICE_GPIO_SWITCH_OFFSET)
#define GPIO_SEG_REG    GPIO_REG(CONFIG_DEVICE_GPIO_SEG_OFFSET)

static void set_led(uint16_t value) {
  mmio_write16(GPIO_LED_REG, value);
  check(mmio_read16(GPIO_LED_REG) == value);
}

static uint16_t get_switches(void) {
  return mmio_read16(GPIO_SWITCH_REG);
}

static void set_seg(uint32_t value) {
  mmio_write32(GPIO_SEG_REG, value);
  check(mmio_read32(GPIO_SEG_REG) == value);
}

static void wait_for_switches(uint16_t expected) {
  while (get_switches() != expected) {
  }
}

int main(void) {
  printf("\nGPIO test\n");

  printf("Stage 1: LED = 0xAAAA, SEG = 76543210.\n");
  printf("Check the outputs, then turn all switches off.\n");
  set_led(0xaaaau);
  set_seg(0x76543210u);
  wait_for_switches(0x0000u);
  printf("All switches are off. Turn any switch on to continue.\n");
  while (get_switches() == 0x0000u) {
  }

  printf("Stage 2: LED = 0x5555, SEG = FEDCBA98.\n");
  printf("Check the outputs, then turn all switches on.\n");
  set_led(0x5555u);
  set_seg(0xfedcba98u);
  wait_for_switches(0xffffu);

  printf("Stage 3: switches now drive LED and the lower four SEG digits.\n");
  printf("Toggle every switch and check the one-to-one mapping.\n");
  while (1) {
    uint16_t switches = get_switches();
    set_led(switches);
    set_seg(0xcafe0000u | (uint32_t)switches);
  }
}
