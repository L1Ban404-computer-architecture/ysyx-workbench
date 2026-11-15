#pragma once

#include <cstdint>

#include "memory/address_space.hpp"

namespace nemu::device {

/// REF 的无状态 MMIO 读：不访问设备后端，所有宽度均确定性返回零。
template <typename Device>
memory::AccessStatus replayRead(Device &, std::uint32_t, unsigned,
                                Word *data) noexcept {
  *data = 0;
  return memory::AccessStatus::kOk;
}

/// REF 的无状态 MMIO 写：认可总线访问但不建立状态或产生外部副作用。
template <typename Device>
memory::AccessStatus replayWrite(Device &, std::uint32_t, unsigned,
                                 Word) noexcept {
  return memory::AccessStatus::kOk;
}

}  // namespace nemu::device
