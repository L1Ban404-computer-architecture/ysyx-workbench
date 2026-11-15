#include "address_trace.h"

#include "logger.h"

AddressTraceWriter::~AddressTraceWriter() {
  if (file_ != nullptr) std::fclose(file_);
}

bool AddressTraceWriter::Open(const std::string &path, const char *name) {
  if (file_ != nullptr) {
    std::fclose(file_);
    file_ = nullptr;
  }
  path_ = path;
  name_ = name;
  file_ = std::fopen(path.c_str(), "wb");
  if (file_ == nullptr) {
    RunnerLog(true, "cannot open %s %s\n", name_.c_str(), path_.c_str());
    return false;
  }
  return true;
}

bool AddressTraceWriter::Write(std::uint32_t address) {
  if (file_ == nullptr) return false;
  const unsigned char bytes[4] = {
      static_cast<unsigned char>(address),
      static_cast<unsigned char>(address >> 8),
      static_cast<unsigned char>(address >> 16),
      static_cast<unsigned char>(address >> 24),
  };
  if (std::fwrite(bytes, 1, sizeof(bytes), file_) != sizeof(bytes)) {
    RunnerLog(true, "cannot write %s %s\n", name_.c_str(), path_.c_str());
    return false;
  }
  return true;
}
