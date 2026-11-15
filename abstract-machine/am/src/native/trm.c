#include <am.h>
#include <stdio.h>
#include <klib-macros.h>

void __am_platform_dummy();
void __am_exit_platform(int code);

void trm_init() {
  // 显式引用使静态库链接器拉入带 constructor 的 platform.c。
  __am_platform_dummy();
}

void putch(char ch) {
  putchar(ch);
}

void halt(int code) {
  // 不依赖 printf，确保 klib 或宿主 stdio 状态异常时仍能报告退出码。
  const char *fmt = "Exit code = 40h\n";
  for (const char *p = fmt; *p; p++) {
    char ch = *p;
    if (ch == '0' || ch == '4') {
      ch = "0123456789abcdef"[(code >> (ch - '0')) & 0xf];
    }
    putch(ch);
  }
  __am_exit_platform(code);
  putstr("Should not reach here!\n");
  while (1);
}

Area heap = {};
