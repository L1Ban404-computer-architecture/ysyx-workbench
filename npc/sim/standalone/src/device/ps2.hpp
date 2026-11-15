#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "memory/address_space.hpp"

namespace mini_soc::device {
/// 接收宿主键盘事件并提供原始 PS/2 Set-2 扫描码的 16 项 FIFO。
class Ps2 {
public:
  Ps2() = default;
  Ps2(const Ps2 &) = delete;
  Ps2 &operator=(const Ps2 &) = delete;
  ~Ps2();

  /// 按契约映射寄存器并初始化 SDL events。
  int initialize(memory::AddressSpace &) noexcept;
  /// 清空所有尚未被软件读取的扫描码。
  void reset() noexcept;
  /// 将一个 SDL 扫描码转换成 Set-2 make/break 序列并入队。
  void enqueueKey(std::uint32_t scancode, bool keydown) noexcept;

private:
  static constexpr std::size_t kFifoCapacity = 16;

  static bus::AccessStatus read(Ps2 &, std::uint32_t, bus::TransferSize,
                                std::uint32_t *) noexcept;
  static bus::AccessStatus write(Ps2 &, std::uint32_t, bus::TransferSize,
                                 std::uint32_t, std::uint8_t) noexcept;
  void push(std::uint8_t scancode) noexcept;
  std::uint8_t pop() noexcept;

  std::array<std::uint8_t, kFifoCapacity> fifo_{};
  std::size_t read_position_ = 0;
  std::size_t write_position_ = 0;
  std::size_t count_ = 0;
  bool events_initialized_ = false;
};
} // namespace mini_soc::device
