#pragma once

#include <cstdint>

#include "memory/address_space.hpp"

namespace mini_soc::device {

/// 与 riscv-nemu 行为一致的最小只读 CLINT mtime 模型。
///
/// 当前平台不实现 mtimecmp、msip 或中断；mtime 每退休一条 DUT 指令递增一次。
class Clint {
public:
  int initialize(memory::AddressSpace &) noexcept;
  void reset() noexcept { mtime_ = 0; }
  void update(std::uint64_t ticks = 1) noexcept { mtime_ += ticks; }

private:
  static bus::AccessStatus read(Clint &, std::uint32_t, bus::TransferSize,
                                std::uint32_t *) noexcept;

  std::uint64_t mtime_ = 0;
};

} // namespace mini_soc::device
