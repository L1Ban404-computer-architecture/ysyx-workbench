#pragma once

#include <cstddef>

#include <rv_contract.h>

// 生成的 runner 契约是模型地址图与 ISA 配置的唯一来源。这里尽早拒绝
// 不受支持的构建组合，避免在各子模块中重复散落配置判断。
#if CONFIG_XLEN != 32
#error "riscv-nemu supports only the runner RV32/RV32E ABI"
#endif
#if CONFIG_RVE
static_assert(CONFIG_GPR_COUNT == 16, "RV32E requires 16 GPRs");
#else
static_assert(CONFIG_GPR_COUNT == 32, "RV32I requires 32 GPRs");
#endif

namespace nemu::platform {

/// 编译期启用的普通存储区域数，用于确定 Storage 固定数组容量。
inline constexpr std::size_t kMemoryRegionCount =
    CONFIG_HAS_MEMORY_RAM + CONFIG_HAS_MEMORY_SRAM + CONFIG_HAS_MEMORY_MROM +
    CONFIG_HAS_MEMORY_FLASH + CONFIG_HAS_MEMORY_PSRAM +
    CONFIG_HAS_MEMORY_SDRAM;

/// 编译期启用的 MMIO 区域数；每个具体设备恰好注册一个区域。
inline constexpr std::size_t kDeviceRegionCount =
    CONFIG_HAS_DEVICE_CLINT + CONFIG_HAS_DEVICE_UART16550 +
    CONFIG_HAS_DEVICE_SPI + CONFIG_HAS_DEVICE_GPIO + CONFIG_HAS_DEVICE_PS2 +
    CONFIG_HAS_DEVICE_VGA;

/// 地址空间区域表的精确容量。运行期不扩容，保证访问热路径不涉及堆分配。
inline constexpr std::size_t kAddressRegionCount =
    kMemoryRegionCount + kDeviceRegionCount;

}  // namespace nemu::platform
