#pragma once
#include <cstdint>
#include "model/platform.h"

namespace ysyx_soc {

/**
 * @brief 判断半开区间 [address, address + width) 是否完整落在指定区域内。
 *
 * 先做相对地址运算，再检查剩余空间，避免直接计算 address + width 产生
 * 无符号整数溢出。零宽度访问不被视为有效总线访问。
 */
constexpr bool contains(std::uint64_t base, std::uint64_t size,
                        std::uint64_t address, std::uint64_t width) noexcept {
  return width != 0 && address >= base && address - base <= size &&
         width <= size - (address - base);
}

/// 判断一次已退休访存是否命中具有副作用的 MMIO 区域。
inline constexpr bool isMmio(std::uint32_t address,
                             std::uint32_t width) noexcept {
  return contains(CONFIG_DEVICE_CLINT_BASE, CONFIG_DEVICE_CLINT_SIZE, address,
                  width) ||
         contains(CONFIG_DEVICE_UART16550_BASE, CONFIG_DEVICE_UART16550_SIZE,
                  address, width) ||
         contains(CONFIG_DEVICE_SPI_BASE, CONFIG_DEVICE_SPI_SIZE, address,
                  width) ||
         contains(CONFIG_DEVICE_GPIO_BASE, CONFIG_DEVICE_GPIO_SIZE, address,
                  width) ||
         contains(CONFIG_DEVICE_PS2_BASE, CONFIG_DEVICE_PS2_SIZE, address,
                  width) ||
         contains(CONFIG_DEVICE_VGA_BASE, CONFIG_DEVICE_VGA_SIZE, address,
                  width);
}

}  // namespace ysyx_soc
