#include <am.h>
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <assert.h>
#include <errno.h>
#include <termios.h>
#include <stdlib.h>

static struct termios orig_termios;
static int termios_configured;

void __am_uart_cleanup() {
  if (termios_configured) tcsetattr(STDIN_FILENO, TCSANOW, &orig_termios);
}

void __am_uart_init() {
  // 非阻塞标志对终端和重定向输入都适用；termios 只对真实 TTY 修改。
  int ret = fcntl(STDIN_FILENO, F_GETFL);
  assert(ret != -1);
  int flag = ret | O_NONBLOCK;
  ret = fcntl(STDIN_FILENO, F_SETFL, flag);
  assert(ret != -1);
  
  if (isatty(STDIN_FILENO) && tcgetattr(STDIN_FILENO, &orig_termios) == 0) {
    struct termios new_termios = orig_termios;
    new_termios.c_lflag &= ~(ICANON | ECHO);
    if (tcsetattr(STDIN_FILENO, TCSANOW, &new_termios) == 0) {
      termios_configured = 1;
      atexit(__am_uart_cleanup);
    }
  }
}

void __am_uart_config(AM_UART_CONFIG_T *cfg) {
  cfg->present = true;
}

void __am_uart_tx(AM_UART_TX_T *uart) {
  putchar(uart->data);
}

void __am_uart_rx(AM_UART_RX_T *uart) {
  // AM_UART_RX 使用 char 承载结果，沿用 native 后端以 -1 表示暂时无输入。
  int ret = fgetc(stdin);
  if (ret == EOF) ret = -1;
  uart->data = ret;
}
