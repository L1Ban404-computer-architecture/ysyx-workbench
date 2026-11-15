#pragma once

#include <cstddef>
#include <cstdint>

#include <rv_contract.h>

#if CONFIG_XLEN != 32 || (CONFIG_RVE != 0 && CONFIG_RVE != 1)
#error "mini-soc requires an RV32I/E contract"
#endif
static_assert(CONFIG_GPR_COUNT == (CONFIG_RVE ? 16 : 32));

namespace mini_soc::config {

// 下列数量直接决定 AddressSpace 和 Storage 的静态容量。CLINT 与其它宿主设备
// 一样注册进统一地址空间，因此也占用一个设备区域槽位。
inline constexpr std::size_t kMemoryRegionCount =
    CONFIG_HAS_MEMORY_RAM + CONFIG_HAS_MEMORY_SRAM + CONFIG_HAS_MEMORY_MROM + CONFIG_HAS_MEMORY_FLASH +
    CONFIG_HAS_MEMORY_PSRAM + CONFIG_HAS_MEMORY_SDRAM;
inline constexpr std::size_t kDeviceRegionCount =
    CONFIG_HAS_DEVICE_CLINT + CONFIG_HAS_DEVICE_UART16550 +
    CONFIG_HAS_DEVICE_SPI + CONFIG_HAS_DEVICE_GPIO + CONFIG_HAS_DEVICE_PS2 +
    CONFIG_HAS_DEVICE_VGA;
inline constexpr std::size_t kAddressRegionCount =
    kMemoryRegionCount + kDeviceRegionCount;

constexpr bool fits(std::uint64_t size, std::uint64_t offset,
                    std::uint64_t width) noexcept {
  // 先做减法前的边界检查，避免 offset + width 在无符号整数上溢出。
  return width != 0 && offset <= size && width <= size - offset;
}

constexpr bool overlaps(std::uint64_t lhs_offset, std::uint64_t lhs_size,
                        std::uint64_t rhs_offset,
                        std::uint64_t rhs_size) noexcept {
  return lhs_offset < rhs_offset + rhs_size &&
         rhs_offset < lhs_offset + lhs_size;
}

#if CONFIG_HAS_DEVICE_CLINT
static_assert(fits(CONFIG_DEVICE_CLINT_SIZE,
                   CONFIG_DEVICE_CLINT_MTIME_OFFSET,
                   sizeof(std::uint64_t)));
static_assert((std::uint64_t{CONFIG_DEVICE_CLINT_BASE} +
               CONFIG_DEVICE_CLINT_MTIME_OFFSET) %
                  sizeof(std::uint32_t) ==
              0);
#endif

// 设备实现会按下面的宽度访问寄存器。生成契约若给出越界偏移，应在编译阶段报错，
// 而不是等到运行时破坏设备的寄存器后备存储。
#if CONFIG_HAS_DEVICE_UART16550
static_assert(fits(CONFIG_DEVICE_UART16550_SIZE,
                   CONFIG_DEVICE_UART16550_RBR_OFFSET, 1));
static_assert(fits(CONFIG_DEVICE_UART16550_SIZE,
                   CONFIG_DEVICE_UART16550_IER_OFFSET, 1));
static_assert(fits(CONFIG_DEVICE_UART16550_SIZE,
                   CONFIG_DEVICE_UART16550_IIR_OFFSET, 1));
static_assert(fits(CONFIG_DEVICE_UART16550_SIZE,
                   CONFIG_DEVICE_UART16550_LCR_OFFSET, 1));
static_assert(fits(CONFIG_DEVICE_UART16550_SIZE,
                   CONFIG_DEVICE_UART16550_MCR_OFFSET, 1));
static_assert(fits(CONFIG_DEVICE_UART16550_SIZE,
                   CONFIG_DEVICE_UART16550_LSR_OFFSET, 1));
static_assert(fits(CONFIG_DEVICE_UART16550_SIZE,
                   CONFIG_DEVICE_UART16550_MSR_OFFSET, 1));
static_assert(fits(CONFIG_DEVICE_UART16550_SIZE,
                   CONFIG_DEVICE_UART16550_SCR_OFFSET, 1));
#endif

#if CONFIG_HAS_DEVICE_SPI
static_assert(fits(CONFIG_DEVICE_SPI_SIZE, CONFIG_DEVICE_SPI_RX0_OFFSET, 4));
static_assert(fits(CONFIG_DEVICE_SPI_SIZE, CONFIG_DEVICE_SPI_RX1_OFFSET, 4));
static_assert(fits(CONFIG_DEVICE_SPI_SIZE, CONFIG_DEVICE_SPI_RX2_OFFSET, 4));
static_assert(fits(CONFIG_DEVICE_SPI_SIZE, CONFIG_DEVICE_SPI_RX3_OFFSET, 4));
static_assert(fits(CONFIG_DEVICE_SPI_SIZE, CONFIG_DEVICE_SPI_CTRL_OFFSET, 4));
static_assert(fits(CONFIG_DEVICE_SPI_SIZE, CONFIG_DEVICE_SPI_DIVIDER_OFFSET,
                   4));
static_assert(fits(CONFIG_DEVICE_SPI_SIZE, CONFIG_DEVICE_SPI_SS_OFFSET, 4));
#endif

#if CONFIG_HAS_DEVICE_GPIO
static_assert(fits(CONFIG_DEVICE_GPIO_SIZE, CONFIG_DEVICE_GPIO_LED_OFFSET, 4));
static_assert(fits(CONFIG_DEVICE_GPIO_SIZE, CONFIG_DEVICE_GPIO_SWITCH_OFFSET,
                   4));
static_assert(fits(CONFIG_DEVICE_GPIO_SIZE, CONFIG_DEVICE_GPIO_SEG_OFFSET, 4));
#endif

#if CONFIG_HAS_DEVICE_PS2
static_assert(fits(CONFIG_DEVICE_PS2_SIZE, CONFIG_DEVICE_PS2_DATA_OFFSET, 4));
static_assert(fits(CONFIG_DEVICE_PS2_SIZE, CONFIG_DEVICE_PS2_STATUS_OFFSET, 4));
static_assert((std::uint64_t{CONFIG_DEVICE_PS2_BASE} +
               CONFIG_DEVICE_PS2_DATA_OFFSET) %
                  sizeof(std::uint32_t) ==
              0);
static_assert((std::uint64_t{CONFIG_DEVICE_PS2_BASE} +
               CONFIG_DEVICE_PS2_STATUS_OFFSET) %
                  sizeof(std::uint32_t) ==
              0);
static_assert(!overlaps(CONFIG_DEVICE_PS2_DATA_OFFSET,
                        sizeof(std::uint32_t),
                        CONFIG_DEVICE_PS2_STATUS_OFFSET,
                        sizeof(std::uint32_t)));
#endif

#if CONFIG_HAS_DEVICE_VGA
inline constexpr std::uint64_t kVgaVisibleFramebufferSize =
    640ull * 480 * sizeof(std::uint32_t);
static_assert(fits(CONFIG_DEVICE_VGA_SIZE, CONFIG_DEVICE_VGA_FRAMEBUFFER_OFFSET,
                   kVgaVisibleFramebufferSize));
static_assert(fits(CONFIG_DEVICE_VGA_SIZE, CONFIG_DEVICE_VGA_CONTROL_OFFSET,
                   sizeof(std::uint32_t)));
static_assert(fits(CONFIG_DEVICE_VGA_SIZE, CONFIG_DEVICE_VGA_SYNC_OFFSET,
                   sizeof(std::uint32_t)));
static_assert((std::uint64_t{CONFIG_DEVICE_VGA_BASE} +
               CONFIG_DEVICE_VGA_FRAMEBUFFER_OFFSET) %
                  sizeof(std::uint32_t) ==
              0);
static_assert((std::uint64_t{CONFIG_DEVICE_VGA_BASE} +
               CONFIG_DEVICE_VGA_CONTROL_OFFSET) %
                  sizeof(std::uint32_t) ==
              0);
static_assert((std::uint64_t{CONFIG_DEVICE_VGA_BASE} +
               CONFIG_DEVICE_VGA_SYNC_OFFSET) %
                  sizeof(std::uint32_t) ==
              0);
static_assert(CONFIG_DEVICE_VGA_SYNC_OFFSET ==
              CONFIG_DEVICE_VGA_CONTROL_OFFSET + sizeof(std::uint32_t));
static_assert(!overlaps(CONFIG_DEVICE_VGA_FRAMEBUFFER_OFFSET,
                        kVgaVisibleFramebufferSize,
                        CONFIG_DEVICE_VGA_CONTROL_OFFSET,
                        2 * sizeof(std::uint32_t)));
#endif

} // namespace mini_soc::config
