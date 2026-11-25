#include "trace.h"

void TraceOutputs::WriteMemoryAddressTrace(uint32_t address) {
  // 地址流无文件头，每个访存地址固定占 4 个小端字节。
  const unsigned char bytes[4] = {
      static_cast<unsigned char>(address),
      static_cast<unsigned char>(address >> 8),
      static_cast<unsigned char>(address >> 16),
      static_cast<unsigned char>(address >> 24),
  };
  std::fwrite(bytes, 1, sizeof(bytes), mtrace_.get());
}
