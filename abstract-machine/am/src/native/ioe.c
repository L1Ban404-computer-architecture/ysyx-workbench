#include <am.h>
#include <klib.h>

// native 设备后端仍保持原有能力；这里只统一 DEVREG 的读写分发、初始化和
// 错误语义，使越界寄存器不会通过数组下标形成未定义行为。
bool __am_has_ioe = false;
static bool ioe_init_done = false;

void __am_timer_init(void);
void __am_gpu_init(void);
void __am_input_init(void);
void __am_uart_init(void);
void __am_audio_init(void);
void __am_disk_init(void);
void __am_input_config(AM_INPUT_CONFIG_T *);
void __am_timer_config(AM_TIMER_CONFIG_T *);
void __am_timer_rtc(AM_TIMER_RTC_T *);
void __am_timer_uptime(AM_TIMER_UPTIME_T *);
void __am_input_keybrd(AM_INPUT_KEYBRD_T *);
void __am_gpu_config(AM_GPU_CONFIG_T *);
void __am_gpu_status(AM_GPU_STATUS_T *);
void __am_gpu_fbdraw(AM_GPU_FBDRAW_T *);
void __am_uart_config(AM_UART_CONFIG_T *);
void __am_uart_tx(AM_UART_TX_T *);
void __am_uart_rx(AM_UART_RX_T *);
void __am_audio_config(AM_AUDIO_CONFIG_T *);
void __am_audio_ctrl(AM_AUDIO_CTRL_T *);
void __am_audio_status(AM_AUDIO_STATUS_T *);
void __am_audio_play(AM_AUDIO_PLAY_T *);
void __am_disk_config(AM_DISK_CONFIG_T *);
void __am_disk_status(AM_DISK_STATUS_T *);
void __am_disk_blkio(AM_DISK_BLKIO_T *);

static void invalid_access(const char *operation, int reg) {
  printf("native IOE: cannot %s DEVREG %d\n", operation, reg);
  halt(1);
}

void __am_ioe_init(void) {
  // 多个入口可能触发延迟初始化，设备资源只创建一次。
  if (ioe_init_done) return;
  __am_timer_init();
  __am_gpu_init();
  __am_input_init();
  __am_uart_init();
  __am_audio_init();
  __am_disk_init();
  ioe_init_done = true;
}

bool ioe_init(void) {
  panic_on(cpu_current() != 0, "call ioe_init() in other CPUs");
  panic_on(__am_has_ioe, "double-initialization");
  __am_has_ioe = true;
  return true;
}

static void ensure_initialized(void) {
  if (!ioe_init_done) __am_ioe_init();
}

void ioe_read(int reg, void *buf) {
  // 读写使用独立 switch，直接体现 amdev.h 中每个寄存器的权限。
  ensure_initialized();
  switch (reg) {
    case AM_UART_CONFIG: __am_uart_config(buf); return;
    case AM_UART_RX: __am_uart_rx(buf); return;
    case AM_TIMER_CONFIG: __am_timer_config(buf); return;
    case AM_TIMER_RTC: __am_timer_rtc(buf); return;
    case AM_TIMER_UPTIME: __am_timer_uptime(buf); return;
    case AM_INPUT_CONFIG: __am_input_config(buf); return;
    case AM_INPUT_KEYBRD: __am_input_keybrd(buf); return;
    case AM_GPU_CONFIG: __am_gpu_config(buf); return;
    case AM_GPU_STATUS: __am_gpu_status(buf); return;
    case AM_AUDIO_CONFIG: __am_audio_config(buf); return;
    case AM_AUDIO_STATUS: __am_audio_status(buf); return;
    case AM_DISK_CONFIG: __am_disk_config(buf); return;
    case AM_DISK_STATUS: __am_disk_status(buf); return;
    case AM_NET_CONFIG:
      // native 尚无网络后端，但读取必须返回完整且稳定的零值。
      *(AM_NET_CONFIG_T *)buf = (AM_NET_CONFIG_T) {0};
      return;
    case AM_NET_STATUS:
      *(AM_NET_STATUS_T *)buf = (AM_NET_STATUS_T) {0};
      return;
    default: invalid_access("read", reg);
  }
}

void ioe_write(int reg, void *buf) {
  ensure_initialized();
  switch (reg) {
    case AM_UART_TX: __am_uart_tx(buf); return;
    case AM_GPU_FBDRAW: __am_gpu_fbdraw(buf); return;
    case AM_AUDIO_CTRL: __am_audio_ctrl(buf); return;
    case AM_AUDIO_PLAY: __am_audio_play(buf); return;
    case AM_DISK_BLKIO: __am_disk_blkio(buf); return;
    case AM_GPU_MEMCPY:
    case AM_GPU_RENDER:
    case AM_NET_TX:
    case AM_NET_RX:
      // GPU 加速接口和网络接口未实现；对应写入安全忽略。
      (void)buf;
      return;
    default: invalid_access("write", reg);
  }
}
