#include <am.h>
#include <nemu.h>
#include <stdint.h>

#define SYNC_ADDR (VGACTL_ADDR + 4)

void __am_gpu_init() {
  // int i;
  // int w = inw(VGACTL_ADDR + 2); // TODO: get the correct width
  // int h = inw(VGACTL_ADDR);     // TODO: get the correct height
  // uint32_t *fb = (uint32_t *)(uintptr_t)FB_ADDR;
  // for (i = 0; i < w * h; i++)
  //   fb[i] = i;
  // outl(SYNC_ADDR, 1);
}

void __am_gpu_config(AM_GPU_CONFIG_T *cfg) {
  *cfg = (AM_GPU_CONFIG_T){.present = true,    // TODO
                           .has_accel = false, // TODO
                           .width = inw(VGACTL_ADDR + 2),
                           .height = inw(VGACTL_ADDR),
                           .vmemsz = 0}; // TODO
}

void __am_gpu_fbdraw(AM_GPU_FBDRAW_T *ctl) {
  if (ctl->sync) {
    outl(SYNC_ADDR, 1);
  }
  int w = inw(VGACTL_ADDR + 2);
  uint32_t *pixels = ctl->pixels;
  uintptr_t addr0 = FB_ADDR + ctl->y * w * 4 + ctl->x * 4;
  for (int i = 0; i < ctl->h; i++) {
    uintptr_t addr = addr0 + i * w * 4;
    for (int j = 0; j < ctl->w; j++) {
      outl(addr, *(pixels++));
      addr += 4;
    }
  }
}

void __am_gpu_status(AM_GPU_STATUS_T *status) { status->ready = true; }
