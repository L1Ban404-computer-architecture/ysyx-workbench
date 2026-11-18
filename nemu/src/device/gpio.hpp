#pragma once

#include "device/device_mode.hpp"
#include "memory/address_space.hpp"
#include "memory/backing.hpp"

namespace nemu::device {

/// GPIO 最小确定性模型。
///
/// LED 和数码管寄存器由字节后端保存；拨码开关是只读输入且固定返回 0，写入被忽略。
class Gpio {
 public:
  /// 校验寄存器偏移并注册 MMIO；功能模式额外分配寄存器后端。
  int initialize(memory::AddressSpace &space, DeviceMode mode) noexcept;
  /// 清零所有可写输出寄存器。
  void reset() noexcept { bytes_.clear(); }

 private:
  static memory::AccessStatus read(Gpio &, std::uint32_t, unsigned,
                                   Word *) noexcept;
  static memory::AccessStatus write(Gpio &, std::uint32_t, unsigned,
                                    Word) noexcept;
  /// 判断一个字节偏移是否属于四字节拨码开关寄存器。
  static bool switchByte(std::uint32_t offset) noexcept;
  memory::ByteBacking bytes_;
};

}  // namespace nemu::device
