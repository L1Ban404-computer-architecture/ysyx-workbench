#ifndef RISCV_RUNNER_IOE_H__
#define RISCV_RUNNER_IOE_H__

#include <am.h>
#include <stdint.h>

// IOE 调度使用的定型设备接口。输入解码与帧缓冲绘制也供 AM 应用集成层复用。
void __am_uart_config(AM_UART_CONFIG_T *cfg);
void __am_uart_tx(AM_UART_TX_T *tx);
void __am_uart_rx(AM_UART_RX_T *rx);

void __am_timer_config(AM_TIMER_CONFIG_T *cfg);
void __am_timer_rtc(AM_TIMER_RTC_T *rtc);
void __am_timer_uptime(AM_TIMER_UPTIME_T *uptime);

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
