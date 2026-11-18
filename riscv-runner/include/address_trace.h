#pragma once

#include <cstdint>
#include <cstdio>
#include <string>

/** @brief 将 RV32 地址写成小端 uint32 二进制流。 */
class AddressTraceWriter {
 public:
  AddressTraceWriter() = default;
  AddressTraceWriter(const AddressTraceWriter &) = delete;
  AddressTraceWriter &operator=(const AddressTraceWriter &) = delete;
  ~AddressTraceWriter();

  bool Open(const std::string &path, const char *name);
  bool Write(std::uint32_t address);

 private:
  std::FILE *file_ = nullptr;
  std::string path_;
  std::string name_;
};
