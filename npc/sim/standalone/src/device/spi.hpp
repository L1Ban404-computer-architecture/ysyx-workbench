#pragma once

#include "device/register_backing.hpp"
#include "memory/address_space.hpp"

namespace mini_soc::device {
/// 无真实从设备后端的确定性 SPI 控制器模型。
///
/// 普通寄存器保留写入值；软件置位 CTRL.GO 后，模型同步完成一次“全零接收”的
/// 传输并自动清除 GO，足以让轮询式驱动继续运行。
class Spi : private RegisterBacking {
public:
  /// 分配寄存器后备并按契约映射 SPI；契约未启用时为空操作。
  int initialize(memory::AddressSpace &) noexcept;
  /// 清零控制、分频、片选及收发数据寄存器。
  void reset() noexcept { clear(); }

private:
  static bus::AccessStatus readDevice(Spi &, std::uint32_t,
                                      bus::TransferSize,
                                      std::uint32_t *) noexcept;
  static bus::AccessStatus writeDevice(Spi &, std::uint32_t,
                                       bus::TransferSize, std::uint32_t,
                                       std::uint8_t) noexcept;
};
} // namespace mini_soc::device
