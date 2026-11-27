#pragma once

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>

#include "riscv_insttrace.h"

// 按 runner 定义的格式读取退休指令记录。
namespace insttrace {

// 轨迹文件缺失时提示采集方式。
void EnsureTrace(const std::filesystem::path &path);

struct Record {
  std::uint32_t pc = 0;
  std::uint32_t instr = 0;
  std::uint32_t next_pc = 0;
  std::uint32_t target = 0;
  std::uint8_t kind = RV_INSTTRACE_KIND_NONE;
  bool taken = false;
};

class Reader {
 public:
  Reader() = default;
  Reader(const Reader &) = delete;
  Reader &operator=(const Reader &) = delete;
  ~Reader();

  void Open(const char *path);
  // 正常 EOF 返回 false；I/O 错误和非法布局抛出 runtime_error。
  bool Next(Record *record);

 private:
  [[noreturn]] void Fail(const char *message) const;

  std::FILE *file_ = nullptr;
  std::string path_;
};

}  // namespace insttrace
