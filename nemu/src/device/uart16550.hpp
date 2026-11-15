#pragma once

#include <cstdint>

#include "device/device_mode.hpp"
#include "memory/address_space.hpp"

namespace nemu::util { class Logger; }

namespace nemu::device {

/// 16550 UART 的最小寄存器模型。
///
/// 支持 DLAB 复用、基本控制寄存器和发送保持寄存器。发送字符写入实例 Logger；
/// 接收队列和中断未建模，因此 RBR 返回 0、IIR 表示无中断、LSR 表示发送器空闲。
class Uart16550 {
 public:
  /// 验证寄存器布局并注册 MMIO；功能模式额外绑定实例日志。
  int initialize(memory::AddressSpace &space, util::Logger &logger,
                 DeviceMode mode) noexcept;
  /// 清零所有可变寄存器；Logger 绑定保持有效。
  void reset() noexcept;

 private:
  static memory::AccessStatus read(Uart16550 &, std::uint32_t, unsigned,
                                   Word *) noexcept;
  static memory::AccessStatus write(Uart16550 &, std::uint32_t, unsigned,
                                    Word) noexcept;
  std::uint8_t readRegister(std::uint32_t offset) noexcept;
  void writeRegister(std::uint32_t offset, std::uint8_t data) noexcept;

  // logger_ 由 Model 拥有，其生命周期覆盖 DeviceManager 和 Uart16550。
  util::Logger *logger_ = nullptr;
  // DLL/DLM 与 RBR/THR/IER 依据 LCR.DLAB 复用相同地址。
  int received_ = -1;
  std::uint8_t dll_ = 0, dlm_ = 0, ier_ = 0, fcr_ = 0;
  std::uint8_t lcr_ = 0, mcr_ = 0, msr_ = 0, scr_ = 0;
};

}  // namespace nemu::device
