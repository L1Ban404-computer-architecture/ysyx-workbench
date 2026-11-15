#ifndef RISCV_RUNNER_H__
#define RISCV_RUNNER_H__

// runner 平台内部公共定义。地址与设备能力只来自上游生成的只读契约，
// 不在 AM 内维护第二份地址表。
#include <stdint.h>
#include <rv_contract.h>

// UART16550 使用字节宽度寄存器；offset 由契约给出，避免假定固定布局。
#define RUNNER_UART_REG(offset) \
  ((uintptr_t)CONFIG_DEVICE_UART16550_BASE + (uintptr_t)(offset))

// volatile 保证每次访问都真正到达设备，不能被编译器合并或删除。
static inline uint8_t mmio_read8(uintptr_t addr) {
  return *(volatile uint8_t *)addr;
}

static inline uint16_t mmio_read16(uintptr_t addr) {
  return *(volatile uint16_t *)addr;
}

static inline uint32_t mmio_read32(uintptr_t addr) {
  return *(volatile uint32_t *)addr;
}

static inline void mmio_write8(uintptr_t addr, uint8_t data) {
  *(volatile uint8_t *)addr = data;
}

static inline void mmio_write16(uintptr_t addr, uint16_t data) {
  *(volatile uint16_t *)addr = data;
}

static inline void mmio_write32(uintptr_t addr, uint32_t data) {
  *(volatile uint32_t *)addr = data;
}

void __am_uart_init(void);
void __am_uart_putch(char ch);

#endif
