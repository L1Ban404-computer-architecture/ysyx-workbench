#include "utils/log.h"

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

int log_open(Logger *logger, const char *path_prefix, bool console) {
  if (path_prefix == NULL || logger->file != NULL)
    return EINVAL;

  static const char suffix[] = ".log";
  const size_t prefix_size = strlen(path_prefix);
  if (prefix_size > SIZE_MAX - sizeof(suffix))
    return EOVERFLOW;
  char *path = malloc(prefix_size + sizeof(suffix));
  if (path == NULL)
    return ENOMEM;
  memcpy(path, path_prefix, prefix_size);
  memcpy(path + prefix_size, suffix, sizeof(suffix));

  FILE *file = fopen(path, "w");
  const int open_error = errno;
  free(path);
  if (file == NULL)
    return open_error == 0 ? EIO : open_error;
  logger->file = file;
  logger->console = console;
  return 0;
}

void log_close(Logger *logger) {
  if (logger->file != NULL)
    fclose(logger->file);
}

void log_putc(Logger *logger, char ch) {
  // 串口字符逐个刷新，终端立即显示输出。
  if (logger->file != NULL) {
    fputc((unsigned char)ch, logger->file);
    fflush(logger->file);
  }
  if (logger->console) {
    fputc((unsigned char)ch, stdout);
    fflush(stdout);
  }
}
