#include "device/gpio.hpp"

#include <cerrno>

#include "core/platform_config.hpp"
#include "device/replay_mmio.hpp"

namespace nemu::device {
namespace {
constexpr bool offsetFits(std::uint64_t size, std::uint64_t offset,
                          std::uint64_t width) noexcept {
  // 使用减法形式避免 offset + width 的无符号溢出。
  return width > 0 && offset <= size && width <= size - offset;
}
}  // namespace

bool Gpio::switchByte(std::uint32_t offset) noexcept {
#if CONFIG_HAS_DEVICE_GPIO
  return offset >= CONFIG_DEVICE_GPIO_SWITCH_OFFSET &&
         offset < CONFIG_DEVICE_GPIO_SWITCH_OFFSET + 4;
#else
  (void)offset;
  return false;
#endif
}

memory::AccessStatus Gpio::read(Gpio &gpio, std::uint32_t offset, unsigned len,
                                Word *data) noexcept {
  // 按字节处理跨寄存器访问，使拨码开关的只读语义在 1/2/4 字节访问下保持一致。
  *data = 0;
  for (unsigned i = 0; i < len; ++i) {
    const std::uint32_t current = offset + i;
    const Word byte = switchByte(current) ? 0 : gpio.bytes_.read(current, 1);
    *data |= byte << (8 * i);
  }
  return memory::AccessStatus::kOk;
}

memory::AccessStatus Gpio::write(Gpio &gpio, std::uint32_t offset,
                                 unsigned len, Word data) noexcept {
  // 对开关字节静默忽略写入，其他字节保留普通寄存器行为。
  for (unsigned i = 0; i < len; ++i) {
    if (!switchByte(offset + i)) {
      gpio.bytes_.write(offset + i, 1, data >> (8 * i));
    }
  }
  return memory::AccessStatus::kOk;
}

int Gpio::initialize(memory::AddressSpace &space, DeviceMode mode) noexcept {
#if CONFIG_HAS_DEVICE_GPIO
  // 生成契约可能来自不同平台，创建实例时再次验证所有必需寄存器位于设备窗口内。
  constexpr std::uint64_t offsets[] = {CONFIG_DEVICE_GPIO_LED_OFFSET,
                                       CONFIG_DEVICE_GPIO_SWITCH_OFFSET,
                                       CONFIG_DEVICE_GPIO_SEG_OFFSET};
  for (const auto offset : offsets) {
    if (!offsetFits(CONFIG_DEVICE_GPIO_SIZE, offset, 4)) return EINVAL;
  }
  constexpr unsigned permissions =
      memory::Permission::kRead | memory::Permission::kWrite;
  if (mode == DeviceMode::kReplayOnly) {
    return space.map<Gpio, replayRead<Gpio>, replayWrite<Gpio>>(
        CONFIG_DEVICE_GPIO_BASE, CONFIG_DEVICE_GPIO_SIZE, permissions,
        memory::RegionKind::kMmio, *this);
  }
  int rc = bytes_.allocate(CONFIG_DEVICE_GPIO_SIZE);
  if (rc != 0) return rc;
  return space.map<Gpio, read, write>(
      CONFIG_DEVICE_GPIO_BASE, CONFIG_DEVICE_GPIO_SIZE,
      permissions, memory::RegionKind::kMmio, *this);
#else
  (void)space;
  (void)mode;
  return 0;
#endif
}

}  // namespace nemu::device
