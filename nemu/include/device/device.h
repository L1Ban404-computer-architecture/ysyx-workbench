#ifndef NEMU_DEVICE_DEVICE_H
#define NEMU_DEVICE_DEVICE_H

#include "memory/paddr.h"
#include "utils/log.h"

typedef enum {
  DEVICE_REPLAY,
  DEVICE_FUNCTIONAL,
} DeviceMode;

typedef struct {
  uint64_t mtime;
} Clint;

typedef struct {
  Logger *logger;
  int received;
  uint8_t dll, dlm, ier, fcr, lcr, mcr, msr, scr;
} Uart16550;

enum { PS2_FIFO_CAPACITY = 16 };

typedef struct {
  uint8_t fifo[PS2_FIFO_CAPACITY];
  size_t read_position;
  size_t write_position;
  size_t count;
  bool events_initialized;
} Ps2;

typedef struct {
  uint8_t *bytes;
  struct SDL_Window *window;
  struct SDL_Renderer *renderer;
  struct SDL_Texture *texture;
  bool video_initialized;
  bool sync_pending;
} Vga;

typedef struct {
  DeviceMode mode;
  Clint clint;
  Uart16550 uart;
  uint8_t *spi;
  uint8_t *gpio;
  Ps2 ps2;
  Vga vga;
  uint64_t last_update_ns;
} Devices;

int init_device(Devices *devices, AddressSpace *space, Logger *logger,
                DeviceMode mode);
void device_destroy(Devices *devices);
bool device_update(Devices *devices);

#endif
