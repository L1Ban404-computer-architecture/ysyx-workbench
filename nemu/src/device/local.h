#ifndef NEMU_DEVICE_LOCAL_H
#define NEMU_DEVICE_LOCAL_H

#include "device/device.h"
#include "io/mmio.h"

// 设备调度层使用的各外设入口。
int clint_init(Clint *clint, AddressSpace *space);
int uart_init(Uart16550 *uart, AddressSpace *space, Logger *logger,
              DeviceMode mode);
int spi_init(uint8_t **bytes, AddressSpace *space, DeviceMode mode);
int gpio_init(uint8_t **bytes, AddressSpace *space, DeviceMode mode);

int ps2_init(Ps2 *ps2, AddressSpace *space, DeviceMode mode);
void ps2_destroy(Ps2 *ps2);
void ps2_enqueue_key(Ps2 *ps2, uint32_t scancode, bool keydown);

int vga_init(Vga *vga, AddressSpace *space, DeviceMode mode);
void vga_destroy(Vga *vga);
void vga_update(Vga *vga);

#endif
