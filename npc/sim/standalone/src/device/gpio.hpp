#pragma once

#include "device/register_backing.hpp"
#include "memory/address_space.hpp"

namespace mini_soc::device {
/// 最小 GPIO 模型：LED/数码管为可读写影子寄存器，拨码开关恒为全零只读输入。
class Gpio : private RegisterBacking {
public:
  /// 分配寄存器后备并按契约映射 GPIO；契约未启用时为空操作。
  int initialize(memory::AddressSpace &) noexcept;
  /// 清除 LED/数码管等可写输出状态。
  void reset() noexcept { clear(); }

private:
  static bool switchByte(std::uint32_t) noexcept;
  static bus::AccessStatus readDevice(Gpio &, std::uint32_t,
                                      bus::TransferSize,
                                      std::uint32_t *) noexcept;
  static bus::AccessStatus writeDevice(Gpio &, std::uint32_t,
                                       bus::TransferSize, std::uint32_t,
                                       std::uint8_t) noexcept;
};
} // namespace mini_soc::device
