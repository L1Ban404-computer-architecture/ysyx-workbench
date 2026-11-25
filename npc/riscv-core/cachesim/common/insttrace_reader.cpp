#include "insttrace_reader.hpp"

#include <stdexcept>

namespace insttrace {

namespace {

std::uint32_t ReadU32(const unsigned char *bytes) {
  return static_cast<std::uint32_t>(bytes[0]) |
         (static_cast<std::uint32_t>(bytes[1]) << 8) |
         (static_cast<std::uint32_t>(bytes[2]) << 16) |
         (static_cast<std::uint32_t>(bytes[3]) << 24);
}

}  // namespace

void EnsureTrace(const std::filesystem::path &path) {
  if (!std::filesystem::is_regular_file(path))
    throw std::runtime_error("trace not found: " + path.string() +
                             "; capture one with make -C <application> run INSTTRACE=1");
}

Reader::~Reader() {
  if (file_ != nullptr) std::fclose(file_);
}

void Reader::Open(const char *path) {
  EnsureTrace(path);
  if (file_ != nullptr) std::fclose(file_);
  path_ = path;
  file_ = std::fopen(path, "rb");
  if (file_ == nullptr) Fail("cannot open insttrace");
}

bool Reader::Next(Record *record) {
  if (file_ == nullptr) Fail("insttrace is not open");
  unsigned char bytes[RV_INSTTRACE_RECORD_SIZE];
  const std::size_t size = std::fread(bytes, 1, sizeof(bytes), file_);
  if (std::ferror(file_) != 0) Fail("cannot read insttrace");
  if (size == 0) return false;
  if (size != sizeof(bytes)) Fail("truncated insttrace record");

  if (bytes[24] > RV_INSTTRACE_KIND_JALR || bytes[25] > 1) {
    Fail("invalid insttrace control-flow kind/taken");
  }
  record->pc = ReadU32(bytes + 8);
  record->instr = ReadU32(bytes + 12);
  record->next_pc = ReadU32(bytes + 16);
  record->target = ReadU32(bytes + 20);
  record->kind = bytes[24];
  record->taken = bytes[25] != 0;
  return true;
}

[[noreturn]] void Reader::Fail(const char *message) const {
  throw std::runtime_error(std::string(message) + ": " + path_ +
                           "; regenerate with INSTTRACE=1");
}

}  // namespace insttrace
