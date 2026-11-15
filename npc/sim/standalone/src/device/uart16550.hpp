#pragma once

#include <cstdint>

#include "memory/address_space.hpp"

namespace mini_soc::utils {
class Logger;
}

namespace mini_soc::device {

/// 确定性的最小 16550 UART 模型。
///
/// 模型实现软件初始化和字符输出所需的寄存器/DLAB 复用，不模拟接收队列、中断或
/// 真实波特率。THR 写入同步转发给 Logger，LSR 始终报告发送路径空闲。
class Uart16550 {
public:
  /// 保存日志接收器并按契约映射 UART；二者生命周期须覆盖 UART 使用期。
  int initialize(memory::AddressSpace &, utils::Logger &) noexcept;
  /// 恢复寄存器上电值，保留日志接收器绑定。
  void reset() noexcept;

private:
  /// 以 UART 的 8 位寄存器粒度实现访问；总线回调只访问请求覆盖的寄存器。
  static bus::AccessStatus read(Uart16550 &, std::uint32_t,
                                bus::TransferSize,
                                std::uint32_t *) noexcept;
  static bus::AccessStatus write(Uart16550 &, std::uint32_t,
                                 bus::TransferSize, std::uint32_t,
                                 std::uint8_t) noexcept;
  std::uint8_t readRegister(std::uint32_t) const noexcept;
  void writeRegister(std::uint32_t, std::uint8_t) noexcept;

  utils::Logger *logger_ = nullptr;
  // DLL/DLM 与 RBR/THR/IER 复用地址，由 LCR.DLAB 选择；其余字段为寄存器影子。
  int received_ = -1;
  std::uint8_t dll_ = 0, dlm_ = 0, ier_ = 0, fcr_ = 0;
  std::uint8_t lcr_ = 0, mcr_ = 0, msr_ = 0, scr_ = 0;
};

} // namespace mini_soc::device
