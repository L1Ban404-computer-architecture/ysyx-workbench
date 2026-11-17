#ifndef RISCV_RUNNER_IOE_H__
#define RISCV_RUNNER_IOE_H__

#include <am.h>
#include <stdint.h>

void __am_input_init(void);
void __am_input_config(AM_INPUT_CONFIG_T *cfg);
void __am_input_keybrd(AM_INPUT_KEYBRD_T *kbd);
bool __am_input_decode(uint8_t scan, AM_INPUT_KEYBRD_T *kbd);

void __am_gpu_config(AM_GPU_CONFIG_T *cfg);
void __am_gpu_status(AM_GPU_STATUS_T *status);
void __am_gpu_fbdraw(AM_GPU_FBDRAW_T *ctl);
void __am_gpu_draw(volatile uint32_t *framebuffer, int width, int height,
                   const AM_GPU_FBDRAW_T *ctl);

#endif
