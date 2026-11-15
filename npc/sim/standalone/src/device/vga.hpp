#pragma once

#include <memory>

#include "device/register_backing.hpp"
#include "memory/address_space.hpp"

namespace mini_soc::device {
/// VGA MMIO、帧缓冲提交状态与 SDL 宿主显示前端。
class Vga : private RegisterBacking {
public:
  Vga();
  Vga(const Vga &) = delete;
  Vga &operator=(const Vga &) = delete;
  ~Vga();

  /// 分配并映射 VGA 窗口，然后建立 SDL 显示资源。
  int initialize(memory::AddressSpace &) noexcept;
  /// 清零设备窗口、取消待提交帧并将宿主窗口恢复为黑屏。
  void reset() noexcept;
  /// 若存在同步请求，则将 framebuffer 提交到宿主窗口。
  void update() noexcept;

private:
  struct Impl;

  static bus::AccessStatus readDevice(Vga &, std::uint32_t,
                                      bus::TransferSize,
                                      std::uint32_t *) noexcept;
  static bus::AccessStatus writeDevice(Vga &, std::uint32_t,
                                       bus::TransferSize, std::uint32_t,
                                       std::uint8_t) noexcept;
  std::unique_ptr<Impl> impl_;
  bool sync_pending_ = false;
};
} // namespace mini_soc::device
