#pragma once

#include "bus/core_bus.hpp"
#include "memory/backing.hpp"

namespace mini_soc::device {

/// 简单 MMIO 设备共用的字节数组寄存器后备。
///
/// 子类可直接复用默认读写，也可在其上叠加只读位、触发位等设备语义。边界检查由
/// AddressSpace 在回调前统一完成。
class RegisterBacking {
protected:
  int allocate(std::size_t size) noexcept { return bytes_.allocate(size); }
  void clear() noexcept { bytes_.clear(); }
  std::uint32_t word(std::uint32_t offset) const noexcept {
    return bytes_.readWord(offset);
  }
  std::uint32_t value(std::uint32_t offset,
                      bus::TransferSize size) const noexcept {
    return bytes_.read(offset, bus::transferBytes(size));
  }
  void setWord(std::uint32_t offset, std::uint32_t data,
               std::uint8_t strobes = 0xf) noexcept {
    bytes_.writeStrobes(offset, data, strobes);
  }
  static bus::AccessStatus read(RegisterBacking &device, std::uint32_t offset,
                                bus::TransferSize size,
                                std::uint32_t *data) noexcept {
    *data = device.value(offset, size);
    return bus::AccessStatus::kOk;
  }
  static bus::AccessStatus write(RegisterBacking &device, std::uint32_t offset,
                                 bus::TransferSize,
                                 std::uint32_t data,
                                 std::uint8_t strobes) noexcept {
    device.bytes_.writeStrobes(offset, data, strobes);
    return bus::AccessStatus::kOk;
  }
  memory::ByteBacking bytes_;
};

} // namespace mini_soc::device
