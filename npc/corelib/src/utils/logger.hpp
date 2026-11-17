#pragma once

#include <cstdio>

namespace mini_soc::utils {

/// UART 字符输出的 RAII 日志接收器。
///
/// 文件由 Logger 独占并在析构时关闭；可选的 console 镜像用于 DUT 交互观察。
/// 每个字符立即刷新，确保仿真异常退出时尽量保留最后的串口上下文。
class Logger {
public:
  Logger() = default;
  Logger(const Logger &) = delete;
  Logger &operator=(const Logger &) = delete;
  ~Logger();

  /// 创建/截断日志文件。一个实例只能成功打开一次，返回 errno 风格错误码。
  int open(const char *path, bool console) noexcept;
  /// 同步写入一个 UART 字符，并按配置复制到 stdout。
  void putc(char ch) noexcept;

private:
  std::FILE *file_ = nullptr;
  bool console_ = false;
};

} // namespace mini_soc::utils
