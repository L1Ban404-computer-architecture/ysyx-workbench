#include "logger.h"

#include <cstdarg>
#include <cstdio>
#include <memory>

namespace {

// monitor 打开和关闭进程日志，各模块通过 RunnerLog 写入。
std::unique_ptr<std::FILE, int (*)(std::FILE *)> g_runner_log{nullptr,
                                                              std::fclose};

} // namespace

void RunnerLogOpen(const char *path) {
  RunnerLogClose();
  g_runner_log.reset(std::fopen(path, "w"));
}

void RunnerLogClose() { g_runner_log.reset(); }

void RunnerLog(bool to_stderr, const char *format, ...) {
  va_list ap;
  va_start(ap, format);
  // 文件和终端各自遍历参数。
  va_list copy;
  va_copy(copy, ap);
  std::vfprintf(g_runner_log.get(), format, copy);
  std::fflush(g_runner_log.get());
  va_end(copy);
  if (to_stderr) {
    std::vfprintf(stderr, format, ap);
    std::fflush(stderr);
  }
  va_end(ap);
}
