#include "utils/logger.hpp"

#include <cerrno>

namespace mini_soc::utils {

Logger::~Logger() {
  if (file_ != nullptr)
    std::fclose(file_);
}

int Logger::open(const char *path, bool console) noexcept {
  // 禁止隐式换文件，避免设备持有 Logger 指针期间日志目的地发生变化。
  if (path == nullptr || file_ != nullptr)
    return EINVAL;
  file_ = std::fopen(path, "w");
  if (file_ == nullptr)
    return errno == 0 ? EIO : errno;
  console_ = console;
  return 0;
}

void Logger::putc(char ch) noexcept {
  if (file_ != nullptr) {
    std::fputc(static_cast<unsigned char>(ch), file_);
    // UART 输出通常用于定位崩溃；牺牲少量吞吐以保证字符及时落盘。
    std::fflush(file_);
  }
  if (console_) {
    std::fputc(static_cast<unsigned char>(ch), stdout);
    std::fflush(stdout);
  }
}

} // namespace mini_soc::utils
