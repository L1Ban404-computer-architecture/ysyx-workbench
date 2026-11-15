#include "logger.h"

#include <cstdarg>
#include <cstdio>

namespace {

FILE *g_runner_log = nullptr;

}  // namespace

bool RunnerLogOpen(const char *path) {
  RunnerLogClose();
  g_runner_log = std::fopen(path, "w");
  if (g_runner_log == nullptr) {
    std::fprintf(stderr, "cannot open runner log %s\n", path);
    return false;
  }
  return true;
}

void RunnerLogClose() {
  if (g_runner_log != nullptr) {
    std::fclose(g_runner_log);
    g_runner_log = nullptr;
  }
}

void RunnerLog(bool to_stderr, const char *format, ...) {
  va_list ap;
  va_start(ap, format);
  if (g_runner_log != nullptr) {
    va_list copy;
    va_copy(copy, ap);
    std::vfprintf(g_runner_log, format, copy);
    std::fflush(g_runner_log);
    va_end(copy);
  }
  if (to_stderr) {
    std::vfprintf(stderr, format, ap);
    std::fflush(stderr);
  }
  va_end(ap);
}
