#include <am.h>
#include <klib-macros.h>
#include <klib.h>
#include <stdarg.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

int printf(const char *fmt, ...) {
  panic("run function printf!");
  char buffer[1024];
  va_list ap;
  va_start(ap, fmt);
  int len = vsnprintf(buffer, sizeof(buffer), fmt, ap);
  va_end(ap);
  for (int i = 0; i < len && buffer[i]; i++) {
    putch(buffer[i]);
  }
  return 0;
}

int vsprintf(char *out, const char *fmt, va_list ap) {
  return vsnprintf(out, -1, fmt, ap);
}

int sprintf(char *out, const char *fmt, ...) {
  va_list ap;
  int ret;
  va_start(ap, fmt);
  ret = vsprintf(out, fmt, ap);
  va_end(ap);
  return ret;
}

int snprintf(char *out, size_t n, const char *fmt, ...) {
  va_list ap;
  int ret;
  va_start(ap, fmt);
  ret = vsnprintf(out, n, fmt, ap);
  va_end(ap);
  return ret;
}

int vsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
  size_t idx = 0;
  for (const char *p = fmt; *p != '\0'; p++) {
    if (*p != '%') {
      if (idx + 1 < n)
        out[idx] = *p;
      idx++;
      continue;
    }
    p++;
    switch (*p) {
    case 'c': {
      char ch = va_arg(ap, int);
      if (idx + 1 < n)
        out[idx] = ch;
      idx++;
      break;
    }
    case 's': {
      const char *str = va_arg(ap, const char *);
      while (*str != '\0') {
        if (idx + 1 < n)
          out[idx] = *str;
        idx++;
        str++;
      }
      break;
    }
    case 'd': {
      int num = va_arg(ap, int);
      char buf[12];
      int len = 0;
      // 用 long 保存，防止溢出
      long long val = num;
      // 处理负号
      if (val < 0) {
        if (idx + 1 < n)
          out[idx] = '-';
        idx++;
        val = -val;
      }

      // 转换为字符串
      do {
        buf[len++] = (val % 10) + '0';
        val /= 10;
      } while (val > 0);

      // 倒序输出
      for (int i = len - 1; i >= 0; i--) {
        if (idx + 1 < n)
          out[idx] = buf[i];
        idx++;
      }
      break;
    }
    case 'x': {
      unsigned int num = va_arg(ap, unsigned int);
      char buf[9];
      int len = 0;
      do {
        int digit = num % 16;
        if (digit < 10)
          buf[len++] = digit + '0';
        else
          buf[len++] = digit - 10 + 'a';
        num /= 16;
      } while (num > 0);
      for (int i = len - 1; i >= 0; i--) {
        if (idx + 1 < n)
          out[idx] = buf[i];
        idx++;
      }
      break;
    }
    case '%': {
      if (idx + 1 < n)
        out[idx] = '%';
      idx++;
      break;
    }
    // 未定义情况保持原样
    default: {
      if (idx + 1 < n)
        out[idx] = '%';
      idx++;
      if (*p != '\0') {
        if (idx + 1 < n)
          out[idx] = *p;
        idx++;
      } else
        p--;
      break;
    }
    }
  }
  if (n > 0) {
    if (idx < n) {
      out[idx] = '\0';
    } else {
      out[n - 1] = '\0';
    }
  }
  return idx;
}
#endif
