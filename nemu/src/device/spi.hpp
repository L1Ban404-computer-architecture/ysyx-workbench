#pragma once

#include "device/device_mode.hpp"
#include "memory/address_space.hpp"
#include "memory/backing.hpp"

namespace nemu::device {

/// SPI 控制器的寄存器级确定性模型。
///
/// 普通寄存器按小端字节保存；软件置位控制寄存器 GO 位时立即完成一次空传输，
/// RX 寄存器清零并自动清除 GO 位，不访问宿主外设。
class Spi {
 public:
  /// 验证寄存器布局并注册 MMIO；功能模式额外分配寄存器后端。
  int initialize(memory::AddressSpace &space, DeviceMode mode) noexcept;
  /// 清零全部 SPI 寄存器。
  void reset() noexcept { bytes_.clear(); }

 private:
  static memory::AccessStatus read(Spi &, std::uint32_t, unsigned,
                                   Word *) noexcept;
  static memory::AccessStatus write(Spi &, std::uint32_t, unsigned,
                                    Word) noexcept;
  memory::ByteBacking bytes_;
};

}  // namespace nemu::device
