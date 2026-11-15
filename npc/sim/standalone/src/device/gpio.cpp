#include "device/gpio.hpp"

#include <rv_contract.h>

namespace mini_soc::device {

int Gpio::initialize(memory::AddressSpace &space) noexcept {
#if CONFIG_HAS_DEVICE_GPIO
  int rc = allocate(CONFIG_DEVICE_GPIO_SIZE);
  if (rc != 0)
    return rc;
  constexpr unsigned permissions =
      memory::Permission::kRead | memory::Permission::kWrite;
  return space.map<Gpio, readDevice, writeDevice>(
      CONFIG_DEVICE_GPIO_BASE, CONFIG_DEVICE_GPIO_SIZE, permissions,
      bus::RegionKind::kMmio, *this);
#else
  (void)space;
  return 0;
#endif
}

bool Gpio::switchByte(std::uint32_t offset) noexcept {
#if CONFIG_HAS_DEVICE_GPIO
  return offset >= CONFIG_DEVICE_GPIO_SWITCH_OFFSET &&
         offset < CONFIG_DEVICE_GPIO_SWITCH_OFFSET + 4;
#else
  (void)offset;
  return false;
#endif
}

bus::AccessStatus Gpio::readDevice(Gpio &gpio, std::uint32_t offset,
                                   bus::TransferSize size,
                                   std::uint32_t *data) noexcept {
  *data = 0;
  const std::uint32_t stored = gpio.value(offset, size);
  const unsigned bytes = bus::transferBytes(size);
  // 一次访问可能部分覆盖 SWITCH，逐 lane 屏蔽可正确处理寄存器边缘。
  for (unsigned lane = 0; lane < bytes; ++lane) {
    if (!switchByte(offset + lane))
      *data |= stored & (0xffu << (8 * lane));
  }
  return bus::AccessStatus::kOk;
}

bus::AccessStatus Gpio::writeDevice(Gpio &gpio, std::uint32_t offset,
                                    bus::TransferSize size,
                                    std::uint32_t data,
                                    std::uint8_t strobes) noexcept {
  std::uint8_t allowed = strobes;
  // 过滤只读开关对应的写通道，其余通道仍按原 strobe 更新。
  for (unsigned lane = 0; lane < bus::transferBytes(size); ++lane)
    if (switchByte(offset + lane))
      allowed &= ~(1u << lane);
  gpio.setWord(offset, data, allowed);
  return bus::AccessStatus::kOk;
}

} // namespace mini_soc::device
