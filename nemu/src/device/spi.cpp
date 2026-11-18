#include "device/spi.hpp"

#include <cerrno>

#include "core/platform_config.hpp"
#include "device/replay_mmio.hpp"

namespace nemu::device {
namespace {
constexpr bool offsetFits(std::uint64_t size, std::uint64_t offset,
                          std::uint64_t width) noexcept {
  return width > 0 && offset <= size && width <= size - offset;
}
}  // namespace

memory::AccessStatus Spi::read(Spi &spi, std::uint32_t offset, unsigned len,
                               Word *data) noexcept {
  *data = spi.bytes_.read(offset, len);
  return memory::AccessStatus::kOk;
}

memory::AccessStatus Spi::write(Spi &spi, std::uint32_t offset, unsigned len,
                                Word data) noexcept {
  spi.bytes_.write(offset, len, data);
#if CONFIG_HAS_DEVICE_SPI
  constexpr std::uint32_t control = CONFIG_DEVICE_SPI_CTRL_OFFSET;
  // 写访问可能只覆盖 CTRL 的某个字节，因此用区间相交而非 offset == control。
  if (offset <= control && offset + len > control) {
    const Word value = spi.bytes_.read(control, 4);
    if ((value & (1u << 8)) != 0) {
      // GO 位表示启动传输。最小模型同步完成并返回全零接收数据。
      spi.bytes_.write(CONFIG_DEVICE_SPI_RX0_OFFSET, 4, 0);
      spi.bytes_.write(CONFIG_DEVICE_SPI_RX1_OFFSET, 4, 0);
      spi.bytes_.write(CONFIG_DEVICE_SPI_RX2_OFFSET, 4, 0);
      spi.bytes_.write(CONFIG_DEVICE_SPI_RX3_OFFSET, 4, 0);
      spi.bytes_.write(control, 4, value & ~(1u << 8));
    }
  }
#endif
  return memory::AccessStatus::kOk;
}

int Spi::initialize(memory::AddressSpace &space, DeviceMode mode) noexcept {
#if CONFIG_HAS_DEVICE_SPI
  // 每个已建模寄存器均按 32 位访问校验，防止配置窗口过小导致后端越界。
  constexpr std::uint64_t offsets[] = {
      CONFIG_DEVICE_SPI_RX0_OFFSET, CONFIG_DEVICE_SPI_RX1_OFFSET,
      CONFIG_DEVICE_SPI_RX2_OFFSET, CONFIG_DEVICE_SPI_RX3_OFFSET,
      CONFIG_DEVICE_SPI_CTRL_OFFSET, CONFIG_DEVICE_SPI_DIVIDER_OFFSET,
      CONFIG_DEVICE_SPI_SS_OFFSET};
  for (const auto offset : offsets) {
    if (!offsetFits(CONFIG_DEVICE_SPI_SIZE, offset, 4)) return EINVAL;
  }
  constexpr unsigned permissions =
      memory::Permission::kRead | memory::Permission::kWrite;
  if (mode == DeviceMode::kReplayOnly) {
    return space.map<Spi, replayRead<Spi>, replayWrite<Spi>>(
        CONFIG_DEVICE_SPI_BASE, CONFIG_DEVICE_SPI_SIZE, permissions,
        memory::RegionKind::kMmio, *this);
  }
  int rc = bytes_.allocate(CONFIG_DEVICE_SPI_SIZE);
  if (rc != 0) return rc;
  return space.map<Spi, read, write>(
      CONFIG_DEVICE_SPI_BASE, CONFIG_DEVICE_SPI_SIZE,
      permissions, memory::RegionKind::kMmio, *this);
#else
  (void)space;
  (void)mode;
  return 0;
#endif
}

}  // namespace nemu::device
