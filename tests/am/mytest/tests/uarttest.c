#include "trap.h"

#define LINE_CAPACITY 128

/* 通过 Abstract Machine 的 UART_TX 设备发送一个字符。 */
static void uart_putch(char ch) {
  io_write(AM_UART_TX, .data = ch);
}

/* 通过 UART_TX 设备发送以 '\0' 结尾的字符串。 */
static void uart_puts(const char *str) {
  while (*str != '\0') {
    uart_putch(*str++);
  }
}

/* 输出一个非负整数。 */
static void uart_putuint(unsigned int value) {
  char digits[10];
  int length = 0;

  do {
    digits[length++] = (char)('0' + value % 10);
    value /= 10;
  } while (value != 0);

  while (length > 0) {
    uart_putch(digits[--length]);
  }
}

/*
 * 从 UART_RX 阻塞读取一个完整行，并将输入字符原样回显到串口。
 *
 * 回车和换行都可以结束一行；CRLF 中的 LF 会被自动丢弃。退格会同时删除
 * 缓冲区中的最后一个字符和终端上的最后一个回显字符。若输入超过缓冲区容量，
 * 仍然继续回显，但返回 false，调用者会报告输入过长。
 */
static bool uart_read_line(char *line, unsigned int capacity) {
  static bool skip_lf;
  unsigned int length = 0;
  bool overflow = false;

  while (1) {
    int ch = (unsigned char)io_read(AM_UART_RX).data;
    if (ch == (unsigned char)-1) {
      continue;
    }

    if (ch == '\n' && skip_lf) {
      skip_lf = false;
      continue;
    }

    if (ch == '\r' || ch == '\n') {
      skip_lf = ch == '\r';
      uart_puts("\n");
      line[length] = '\0';
      return !overflow;
    }

    skip_lf = false;
    if (ch == '\b' || ch == 127) {
      if (length > 0) {
        length--;
        uart_puts("\b \b");
      }
      continue;
    }

    uart_putch((char)ch);
    if (length + 1 < capacity) {
      line[length++] = (char)ch;
    } else {
      overflow = true;
    }
  }
}

/* 将只包含十进制数字的字符串转换为非负整数。 */
static bool uart_parse_uint(const char *str, unsigned int *value) {
  unsigned int result = 0;

  if (*str == '\0') {
    return false;
  }

  while (*str != '\0') {
    if (*str < '0' || *str > '9') {
      return false;
    }

    unsigned int digit = (unsigned int)(*str - '0');
    if (result > ((unsigned int)-1 - digit) / 10) {
      return false;
    }
    result = result * 10 + digit;
    str++;
  }

  *value = result;
  return true;
}

int main(void) {
  if (!io_read(AM_UART_CONFIG).present) {
    return 1;
  }

  uart_puts("\nUART test\n");
  uart_puts("Rule: enter a decimal number and press Enter; ");
  uart_puts("the number will be increased by 1 and printed as the result.\n");

  char line[LINE_CAPACITY];
  while (1) {
    unsigned int value;

    uart_puts("uart> ");
    if (!uart_read_line(line, LINE_CAPACITY)) {
      uart_puts("Error: input is too long.\n");
      continue;
    }
    if (!uart_parse_uint(line, &value)) {
      uart_puts("Error: invalid number: \"");
      uart_puts(line);
      uart_puts("\"\n");
      continue;
    }

    if (value == (unsigned int)-1) {
      uart_puts("Error: number is too large: \"");
      uart_puts(line);
      uart_puts("\"\n");
      continue;
    }

    uart_puts("Result: ");
    uart_putuint(value + 1);
    uart_puts("\n");
  }
}
