#include <am.h>
#include <klib-macros.h>
#include <runner.h>

extern char _heap_start, _heap_end;
int main(const char *args);

// 堆边界由链接布局确定，不再假设 Flash 和运行时 RAM 连续。
Area heap = RANGE(&_heap_start, &_heap_end);
// 最终生成 bin 时，参数注入工具会原位替换这个定长区域。
static const char mainargs[MAINARGS_MAX_LEN] = TOSTRING(MAINARGS_PLACEHOLDER); // defined in CFLAGS

static void uart_puts(const char *s) {
  while (*s != '\0') putch(*s++);
}

static void uart_put_hex32(uint32_t value) {
  static const char digits[] = "0123456789abcdef";
  for (int shift = 28; shift >= 0; shift -= 4) {
    putch(digits[(value >> shift) & 0xf]);
  }
}

static void uart_put_u32(uint32_t value) {
  char digits[10];
  int count = 0;
  do {
    digits[count++] = (char)('0' + value % 10);
    value /= 10;
  } while (value != 0);
  while (count != 0) putch(digits[--count]);
}

static void report_hart_identity(void) {
  uint32_t mvendorid;
  uint32_t marchid;
  // 使用 CSR 的数值编号，避免依赖特定版本汇编器是否内建助记符名称。
  asm volatile("csrr %0, 0xf11" : "=r"(mvendorid));
  asm volatile("csrr %0, 0xf12" : "=r"(marchid));

  uart_puts("mvendorid = 0x");
  uart_put_hex32(mvendorid);
  uart_puts(" (ysyx)\n");
  uart_puts("marchid = ");
  uart_put_u32(marchid);
  uart_puts(" (0x");
  uart_put_hex32(marchid);
  uart_puts(")\n");

#if CONFIG_HAS_DEVICE_GPIO
  // GPIO SEG 的八个半字节依次驱动八位数码管，故写入学号的 packed BCD。
  mmio_write32((uintptr_t)CONFIG_DEVICE_GPIO_BASE +
                   (uintptr_t)CONFIG_DEVICE_GPIO_SEG_OFFSET,
               0x25080230u);
#endif
}

void putch(char ch) {
  __am_uart_putch(ch);
}

void halt(int code) {
#ifdef AM_STANDALONE
  extern volatile uint32_t __am_exit;
  __am_exit = (uint32_t)code;
#endif
  asm volatile("mv a0, %0; ebreak" : :"r"(code));
  while (1);
}

void _trm_init(void) {
  // 应用段的搬运和 BSS 清零已由二级 bootloader 完成。
  __am_uart_init();
  // 在进入其余启动代码和 main 前安装兜底 trap 入口；应用随后仍可替换 handler。
  cte_init(NULL);
  report_hart_identity();
  int ret = main(mainargs);
  halt(ret);
}
