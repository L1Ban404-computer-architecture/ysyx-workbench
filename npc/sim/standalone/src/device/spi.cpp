#include "device/spi.hpp"

#include <rv_contract.h>

namespace mini_soc::device {

int Spi::initialize(memory::AddressSpace &space) noexcept {
#if CONFIG_HAS_DEVICE_SPI
  int rc = allocate(CONFIG_DEVICE_SPI_SIZE);
  if (rc != 0)
    return rc;
  constexpr unsigned permissions =
      memory::Permission::kRead | memory::Permission::kWrite;
  return space.map<Spi, readDevice, writeDevice>(
      CONFIG_DEVICE_SPI_BASE, CONFIG_DEVICE_SPI_SIZE, permissions,
      bus::RegionKind::kMmio, *this);
#else
  (void)space;
  return 0;
#endif
}

bus::AccessStatus Spi::readDevice(Spi &spi, std::uint32_t offset,
                                  bus::TransferSize size,
                                  std::uint32_t *data) noexcept {
  (void)size;
  *data = spi.value(offset, size);
  return bus::AccessStatus::kOk;
}

bus::AccessStatus Spi::writeDevice(Spi &spi, std::uint32_t offset,
                                   bus::TransferSize size,
                                   std::uint32_t data,
                                   std::uint8_t strobes) noexcept {
  (void)size;
  spi.setWord(offset, data, strobes);
#if CONFIG_HAS_DEVICE_SPI
  // CTRL 可能位于当前 32 位事务的任一字节通道，因此按实际 strobe 判断是否触碰。
  bool touches_control = false;
  for (unsigned lane = 0; lane < bus::transferBytes(size); ++lane) {
    const std::uint32_t byte = offset + lane;
    if ((strobes & (1u << lane)) != 0 &&
        byte >= CONFIG_DEVICE_SPI_CTRL_OFFSET &&
        byte < CONFIG_DEVICE_SPI_CTRL_OFFSET + 4)
      touches_control = true;
  }
  if (touches_control) {
    const std::uint32_t control = spi.word(CONFIG_DEVICE_SPI_CTRL_OFFSET);
    if ((control & (1u << 8)) != 0) {
      // 没有 SD/SPI 后端：以全零接收数据确定性地完成传输，并清除 GO(bit 8)。
      spi.setWord(CONFIG_DEVICE_SPI_RX0_OFFSET, 0);
      spi.setWord(CONFIG_DEVICE_SPI_RX1_OFFSET, 0);
      spi.setWord(CONFIG_DEVICE_SPI_RX2_OFFSET, 0);
      spi.setWord(CONFIG_DEVICE_SPI_RX3_OFFSET, 0);
      spi.setWord(CONFIG_DEVICE_SPI_CTRL_OFFSET, control & ~(1u << 8));
    }
  }
#endif
  return bus::AccessStatus::kOk;
}

} // namespace mini_soc::device
