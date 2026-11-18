#pragma once

#include <memory>

#include "device/device_mode.hpp"
#include "memory/address_space.hpp"
#include "memory/backing.hpp"

namespace nemu::device {

/// VGA MMIO、提交寄存器与宿主显示前端。
class Vga {
 public:
  Vga();
  Vga(const Vga &) = delete;
  Vga &operator=(const Vga &) = delete;
  ~Vga();

  /// 验证并注册 MMIO；功能模式额外分配设备窗口并创建 SDL 显示资源。
  int initialize(memory::AddressSpace &space, DeviceMode mode) noexcept;
  /// 清零帧缓冲和提交状态，并将宿主窗口恢复为黑屏。
  void reset() noexcept;
  /// 若存在同步请求，则将 framebuffer 提交到宿主窗口。
  void update() noexcept;

 private:
  struct Impl;

  static memory::AccessStatus read(Vga &, std::uint32_t, unsigned,
                                   Word *) noexcept;
  static memory::AccessStatus write(Vga &, std::uint32_t, unsigned,
                                    Word) noexcept;
  memory::ByteBacking bytes_;
  std::unique_ptr<Impl> impl_;
  bool sync_pending_ = false;
};

}  // namespace nemu::device
