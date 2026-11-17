#include <am.h>
#include <ioe.h>
#include <klib.h>
#include <am_platform.h>

void __am_uart_config(AM_UART_CONFIG_T *cfg);
void __am_uart_tx(AM_UART_TX_T *tx);
void __am_uart_rx(AM_UART_RX_T *rx);
void __am_timer_config(AM_TIMER_CONFIG_T *cfg);
void __am_timer_rtc(AM_TIMER_RTC_T *rtc);
void __am_timer_uptime(AM_TIMER_UPTIME_T *uptime);

// 直接调用 ioe_read/ioe_write 的代码可能绕过 amdev.h 权限宏，因此这里
// 对未知寄存器和错误方向统一给出可诊断的失败信息。
static void invalid_access(const char *operation, int reg) {
  printf("platform IOE: cannot %s DEVREG %d\n", operation, reg);
  halt(1);
}

bool ioe_init(void) {
  __am_uart_init();
  __am_input_init();
  return true;
}

void ioe_read(int reg, void *buf) {
  // 可用 UART 访问真实设备；其余尚无完整 AM 语义的设备返回确定性零值。
  switch (reg) {
    case AM_UART_CONFIG:
      __am_uart_config(buf);
      return;
    case AM_UART_RX:
      __am_uart_rx(buf);
      return;
    case AM_TIMER_CONFIG:
      __am_timer_config(buf);
      return;
    case AM_TIMER_RTC:
      __am_timer_rtc(buf);
      return;
    case AM_TIMER_UPTIME:
      __am_timer_uptime(buf);
      return;
    case AM_INPUT_CONFIG:
      __am_input_config(buf);
      return;
    case AM_INPUT_KEYBRD:
      __am_input_keybrd(buf);
      return;
    case AM_GPU_CONFIG:
      __am_gpu_config(buf);
      return;
    case AM_GPU_STATUS:
      __am_gpu_status(buf);
      return;
    case AM_AUDIO_CONFIG:
      *(AM_AUDIO_CONFIG_T *)buf = (AM_AUDIO_CONFIG_T) {0};
      return;
    case AM_AUDIO_STATUS:
      *(AM_AUDIO_STATUS_T *)buf = (AM_AUDIO_STATUS_T) {0};
      return;
    case AM_DISK_CONFIG:
      *(AM_DISK_CONFIG_T *)buf = (AM_DISK_CONFIG_T) {0};
      return;
    case AM_DISK_STATUS:
      *(AM_DISK_STATUS_T *)buf = (AM_DISK_STATUS_T) {0};
      return;
    case AM_NET_CONFIG:
      *(AM_NET_CONFIG_T *)buf = (AM_NET_CONFIG_T) {0};
      return;
    case AM_NET_STATUS:
      *(AM_NET_STATUS_T *)buf = (AM_NET_STATUS_T) {0};
      return;
    default:
      invalid_access("read", reg);
  }
}

void ioe_write(int reg, void *buf) {
  switch (reg) {
    case AM_UART_TX:
      __am_uart_tx(buf);
      return;
    case AM_GPU_FBDRAW:
      __am_gpu_fbdraw(buf);
      return;
    case AM_GPU_MEMCPY:
    case AM_GPU_RENDER:
    case AM_AUDIO_CTRL:
    case AM_AUDIO_PLAY:
    case AM_DISK_BLKIO:
    case AM_NET_TX:
    case AM_NET_RX:
      // 已知但不可用设备的写操作安全忽略，绝不访问历史 MMIO 地址。
      (void)buf;
      return;
    default:
      invalid_access("write", reg);
  }
}
