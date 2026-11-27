#ifndef NEMU_UTILS_LOG_H
#define NEMU_UTILS_LOG_H

#include <stdbool.h>
#include <stdio.h>

typedef struct {
  FILE *file;
  bool console;
} Logger;

int log_open(Logger *logger, const char *path_prefix, bool console);
void log_close(Logger *logger);
void log_putc(Logger *logger, char ch);

#endif
