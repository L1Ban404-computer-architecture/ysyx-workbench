#pragma once

#include <chrono>

#include "device/clint.hpp"
#include "device/device_mode.hpp"
#include "device/gpio.hpp"
#include "device/ps2.hpp"
#include "device/spi.hpp"
#include "device/uart16550.hpp"
#include "device/vga.hpp"

namespace nemu::util { class Logger; }

namespace nemu::device {

/// 所有平台设备的值类型组合器。
///
/// 设备之间互不依赖，DeviceManager 只规定注册、模式和复位顺序；不使用设备基类或
/// 虚函数。被契约关闭的设备会在各自 initialize 中编译为空操作。
class DeviceManager {
 public:
  /// 将启用的设备注册到地址空间；功能模式同时建立后端并把 Logger 注入 UART。
  int initialize(memory::AddressSpace &space, util::Logger &logger,
                 DeviceMode mode) noexcept;
  /// 恢复设备寄存器的确定性初始值，不改变地址映射。
  void reset() noexcept;
  /// 更新宿主设备前端；返回是否有设备请求终止模拟。
  bool update() noexcept;

 private:
  Clint clint_;
  Uart16550 uart_;
  Spi spi_;
  Gpio gpio_;
  Ps2 ps2_;
  Vga vga_;
  DeviceMode mode_ = DeviceMode::kReplayOnly;
  std::chrono::steady_clock::time_point last_update_{};
};

}  // namespace nemu::device
