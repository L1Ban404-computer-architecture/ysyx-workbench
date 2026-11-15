#include "device/uart16550.hpp"

#include <rv_contract.h>

#include "utils/logger.hpp"

namespace mini_soc::device {

int Uart16550::initialize(memory::AddressSpace &space,
                          utils::Logger &logger) noexcept {
#if CONFIG_HAS_DEVICE_UART16550
  logger_ = &logger;
  constexpr unsigned permissions =
      memory::Permission::kRead | memory::Permission::kWrite;
  return space.map<Uart16550, read, write>(
      CONFIG_DEVICE_UART16550_BASE, CONFIG_DEVICE_UART16550_SIZE, permissions,
      bus::RegionKind::kMmio, *this);
#else
  (void)space;
  (void)logger;
  return 0;
#endif
}

void Uart16550::reset() noexcept {
  // logger_ 属于模型级资源，复位仅清除 UART 寄存器，不能关闭或替换日志。
  dll_ = dlm_ = ier_ = fcr_ = lcr_ = mcr_ = msr_ = scr_ = 0;
}

std::uint8_t Uart16550::readRegister(std::uint32_t offset) const noexcept {
#if CONFIG_HAS_DEVICE_UART16550
  const bool dlab = (lcr_ & 0x80u) != 0;
  // 16550 的寄存器 0/1 在 DLAB=1 时切换为波特率除数锁存器。
  if (offset == CONFIG_DEVICE_UART16550_RBR_OFFSET)
    return dlab ? dll_ : 0;
  if (offset == CONFIG_DEVICE_UART16550_IER_OFFSET)
    return dlab ? dlm_ : ier_;
  if (offset == CONFIG_DEVICE_UART16550_IIR_OFFSET)
    // bit0=1 表示当前没有待处理的中断。
    return 0x01;
  if (offset == CONFIG_DEVICE_UART16550_LCR_OFFSET)
    return lcr_;
  if (offset == CONFIG_DEVICE_UART16550_MCR_OFFSET)
    return mcr_;
  if (offset == CONFIG_DEVICE_UART16550_LSR_OFFSET)
    // THRE|TEMT 恒为 1：字符在一次 MMIO 写中同步完成输出。
    return 0x60;
  if (offset == CONFIG_DEVICE_UART16550_MSR_OFFSET)
    return msr_;
  if (offset == CONFIG_DEVICE_UART16550_SCR_OFFSET)
    return scr_;
#else
  (void)offset;
#endif
  return 0;
}

void Uart16550::writeRegister(std::uint32_t offset,
                              std::uint8_t data) noexcept {
#if CONFIG_HAS_DEVICE_UART16550
  const bool dlab = (lcr_ & 0x80u) != 0;
  if (offset == CONFIG_DEVICE_UART16550_THR_OFFSET) {
    if (dlab)
      dll_ = data;
    else
      // 未实现发送 FIFO；每次 THR 写恰好产生一个日志字符副作用。
      logger_->putc(static_cast<char>(data));
  } else if (offset == CONFIG_DEVICE_UART16550_IER_OFFSET) {
    if (dlab)
      dlm_ = data;
    else
      ier_ = data;
  } else if (offset == CONFIG_DEVICE_UART16550_FCR_OFFSET)
    fcr_ = data;
  else if (offset == CONFIG_DEVICE_UART16550_LCR_OFFSET)
    lcr_ = data;
  else if (offset == CONFIG_DEVICE_UART16550_MCR_OFFSET)
    mcr_ = data;
  else if (offset == CONFIG_DEVICE_UART16550_MSR_OFFSET)
    msr_ = data;
  else if (offset == CONFIG_DEVICE_UART16550_SCR_OFFSET)
    scr_ = data;
#else
  (void)offset;
  (void)data;
#endif
}

bus::AccessStatus Uart16550::read(Uart16550 &uart, std::uint32_t offset,
                                  bus::TransferSize size,
                                  std::uint32_t *data) noexcept {
  *data = 0;
  for (unsigned lane = 0; lane < bus::transferBytes(size); ++lane)
    *data |= static_cast<std::uint32_t>(uart.readRegister(offset + lane))
             << (8 * lane);
  return bus::AccessStatus::kOk;
}

bus::AccessStatus Uart16550::write(Uart16550 &uart, std::uint32_t offset,
                                   bus::TransferSize size,
                                   std::uint32_t data,
                                   std::uint8_t strobes) noexcept {
  // 只处理 wstrb 选中的寄存器，防止一次窄写误触发相邻 THR 等副作用寄存器。
  for (unsigned lane = 0; lane < bus::transferBytes(size); ++lane) {
    if ((strobes & (1u << lane)) != 0)
      uart.writeRegister(offset + lane,
                         static_cast<std::uint8_t>(data >> (8 * lane)));
  }
  return bus::AccessStatus::kOk;
}

} // namespace mini_soc::device
