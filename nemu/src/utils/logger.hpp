#pragma once

#include <cstdio>

namespace nemu::util {

/// 模型实例私有的字符日志输出。
///
/// Logger 独占 FILE*，禁止复制，析构自动关闭文件。UART 仅保存所属实例 Logger 的
/// 非拥有指针，因此两个模型的 UART 输出与文件生命周期完全隔离。
class Logger {
 public:
  Logger() = default;
  Logger(const Logger &) = delete;
  Logger &operator=(const Logger &) = delete;
  ~Logger();

  /// 创建/截断日志文件，并配置是否同步输出到 stdout。
  int open(const char *path, bool console) noexcept;
  /// 写入一个字符并立即刷新，保持串口日志和退休顺序一致。
  void putc(char ch) noexcept;

 private:
  std::FILE *file_ = nullptr;
  bool console_ = false;
};

}  // namespace nemu::util
