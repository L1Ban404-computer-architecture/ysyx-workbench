#include "utils/logger.hpp"

#include <cerrno>

namespace nemu::util {

Logger::~Logger() {
  if (file_ != nullptr) std::fclose(file_);
}

int Logger::open(const char *path, bool console) noexcept {
  // 单实例只允许打开一次，避免静默替换文件导致设备保存的输出目标含糊。
  if (path == nullptr || file_ != nullptr) return EINVAL;
  file_ = std::fopen(path, "w");
  if (file_ == nullptr) return errno == 0 ? EIO : errno;
  console_ = console;
  return 0;
}

void Logger::putc(char ch) noexcept {
  // 确定性优先于宿主 I/O 吞吐：每个 UART 字符立即可见，崩溃时也尽量保留日志。
  if (file_ != nullptr) {
    std::fputc(static_cast<unsigned char>(ch), file_);
    std::fflush(file_);
  }
  if (console_) {
    std::fputc(static_cast<unsigned char>(ch), stdout);
    std::fflush(stdout);
  }
}

}  // namespace nemu::util
