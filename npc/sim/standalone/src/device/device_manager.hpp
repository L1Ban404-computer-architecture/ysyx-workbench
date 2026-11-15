#pragma once

#include <chrono>

#include "device/clint.hpp"
#include "device/gpio.hpp"
#include "device/ps2.hpp"
#include "device/spi.hpp"
#include "device/uart16550.hpp"
#include "device/vga.hpp"

namespace mini_soc::utils {
class Logger;
}

namespace mini_soc::device {
/// 平台外设的组合根，集中控制映射顺序与复位传播。
///
/// 成员对象采用固定地址存放，因为 AddressSpace 会长期保存指向它们的 context。
class DeviceManager {
public:
  /// 按 runner 契约映射所有启用设备；UART 借用 logger 输出字符。
  int initialize(memory::AddressSpace &, utils::Logger &) noexcept;
  /// 恢复设备上电状态，但保留地址映射和已打开的日志文件。
  void reset() noexcept;
  /// 更新宿主设备前端；返回是否有设备请求退出模拟。
  bool update() noexcept;

private:
  Clint clint_;
  Uart16550 uart_;
  Spi spi_;
  Gpio gpio_;
  Ps2 ps2_;
  Vga vga_;
  std::chrono::steady_clock::time_point last_update_{};
};
} // namespace mini_soc::device
