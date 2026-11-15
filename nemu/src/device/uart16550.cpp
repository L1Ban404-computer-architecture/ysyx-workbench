#include "device/uart16550.hpp"

#include <poll.h>
#include <unistd.h>

#include <cerrno>

#include "core/platform_config.hpp"
#include "device/replay_mmio.hpp"
#include "utils/logger.hpp"

namespace nemu::device {
namespace {

constexpr bool offsetFits(std::uint64_t size, std::uint64_t offset,
                          std::uint64_t width) noexcept {
  return width > 0 && offset <= size && width <= size - offset;
}

}  // namespace

int Uart16550::initialize(memory::AddressSpace &space,
                          util::Logger &logger, DeviceMode mode) noexcept {
#if CONFIG_HAS_DEVICE_UART16550
  // 逐一验证所有可观察寄存器，拒绝不完整的平台契约。
  constexpr std::uint64_t offsets[] = {
      CONFIG_DEVICE_UART16550_RBR_OFFSET, CONFIG_DEVICE_UART16550_IER_OFFSET,
      CONFIG_DEVICE_UART16550_IIR_OFFSET, CONFIG_DEVICE_UART16550_LCR_OFFSET,
      CONFIG_DEVICE_UART16550_MCR_OFFSET, CONFIG_DEVICE_UART16550_LSR_OFFSET,
      CONFIG_DEVICE_UART16550_MSR_OFFSET, CONFIG_DEVICE_UART16550_SCR_OFFSET};
  for (const auto offset : offsets) {
    if (!offsetFits(CONFIG_DEVICE_UART16550_SIZE, offset, 1)) return EINVAL;
  }
  constexpr unsigned permissions =
      memory::Permission::kRead | memory::Permission::kWrite;
  if (mode == DeviceMode::kReplayOnly) {
    return space.map<Uart16550, replayRead<Uart16550>,
                     replayWrite<Uart16550>>(
        CONFIG_DEVICE_UART16550_BASE, CONFIG_DEVICE_UART16550_SIZE,
        permissions, memory::RegionKind::kMmio, *this);
  }
  logger_ = &logger;
  return space.map<Uart16550, read, write>(
      CONFIG_DEVICE_UART16550_BASE, CONFIG_DEVICE_UART16550_SIZE,
      permissions, memory::RegionKind::kMmio, *this);
#else
  (void)space;
  (void)logger;
  (void)mode;
  return 0;
#endif
}

void Uart16550::reset() noexcept {
  received_ = -1;
  dll_ = dlm_ = ier_ = fcr_ = lcr_ = mcr_ = msr_ = scr_ = 0;
}

std::uint8_t Uart16550::readRegister(std::uint32_t offset) noexcept {
#if CONFIG_HAS_DEVICE_UART16550
  const bool dlab = (lcr_ & 0x80u) != 0;
  if (offset == CONFIG_DEVICE_UART16550_LSR_OFFSET) {
    if (received_ < 0) {
      pollfd input{STDIN_FILENO, POLLIN, 0};
      unsigned char ch;
      if (::poll(&input, 1, 0) > 0 && (input.revents & POLLIN) &&
          ::read(STDIN_FILENO, &ch, 1) == 1) received_ = ch;
    }
    return 0x60 | (received_ >= 0 ? 1 : 0);
  }
  if (offset == CONFIG_DEVICE_UART16550_RBR_OFFSET) {
    if (dlab) return dll_;
    const auto value = static_cast<std::uint8_t>(received_ < 0 ? 0 : received_);
    received_ = -1;
    return value;
  }

  // DLAB=1 时前两个寄存器切换为波特率除数低/高字节。
  if (offset == CONFIG_DEVICE_UART16550_RBR_OFFSET) return dlab ? dll_ : 0;
  if (offset == CONFIG_DEVICE_UART16550_IER_OFFSET) return dlab ? dlm_ : ier_;
  if (offset == CONFIG_DEVICE_UART16550_IIR_OFFSET) return 0x01;  // 无中断挂起。
  if (offset == CONFIG_DEVICE_UART16550_LCR_OFFSET) return lcr_;
  if (offset == CONFIG_DEVICE_UART16550_MCR_OFFSET) return mcr_;
  if (offset == CONFIG_DEVICE_UART16550_LSR_OFFSET) return 0x60;  // THR/TEMT 均空闲。
  if (offset == CONFIG_DEVICE_UART16550_MSR_OFFSET) return msr_;
  if (offset == CONFIG_DEVICE_UART16550_SCR_OFFSET) return scr_;
#else
  (void)offset;
#endif
  return 0;
}

void Uart16550::writeRegister(std::uint32_t offset, std::uint8_t data) noexcept {
#if CONFIG_HAS_DEVICE_UART16550
  const bool dlab = (lcr_ & 0x80u) != 0;
  if (offset == CONFIG_DEVICE_UART16550_THR_OFFSET) {
    if (dlab) dll_ = data;
    // 非 DLAB 模式下写 THR 即产生一个按序可见的串口字符。
    else logger_->putc(static_cast<char>(data));
  } else if (offset == CONFIG_DEVICE_UART16550_IER_OFFSET) {
    if (dlab) dlm_ = data;
    else ier_ = data;
  } else if (offset == CONFIG_DEVICE_UART16550_FCR_OFFSET) fcr_ = data;
  else if (offset == CONFIG_DEVICE_UART16550_LCR_OFFSET) lcr_ = data;
  else if (offset == CONFIG_DEVICE_UART16550_MCR_OFFSET) mcr_ = data;
  else if (offset == CONFIG_DEVICE_UART16550_MSR_OFFSET) msr_ = data;
  else if (offset == CONFIG_DEVICE_UART16550_SCR_OFFSET) scr_ = data;
#else
  (void)offset;
  (void)data;
#endif
}

memory::AccessStatus Uart16550::read(Uart16550 &uart, std::uint32_t offset,
                                     unsigned len, Word *data) noexcept {
  // AddressSpace 已验证范围；这里逐字节组合以正确处理寄存器复用和宿主端序。
  *data = 0;
  for (unsigned i = 0; i < len; ++i) {
    *data |= static_cast<Word>(uart.readRegister(offset + i)) << (8 * i);
  }
  return memory::AccessStatus::kOk;
}

memory::AccessStatus Uart16550::write(Uart16550 &uart, std::uint32_t offset,
                                      unsigned len, Word data) noexcept {
  for (unsigned i = 0; i < len; ++i) {
    uart.writeRegister(offset + i, static_cast<std::uint8_t>(data >> (8 * i)));
  }
  return memory::AccessStatus::kOk;
}

}  // namespace nemu::device
