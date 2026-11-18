#include "device/device_manager.hpp"

#include "core/platform_config.hpp"
#include "utils/logger.hpp"

#if CONFIG_HAS_DEVICE_PS2 || CONFIG_HAS_DEVICE_VGA
#include <SDL.h>
#endif

namespace nemu::device {

int DeviceManager::initialize(memory::AddressSpace &space,
                              util::Logger &logger, DeviceMode mode) noexcept {
  // 使用固定顺序使地址重叠和非法配置总是在同一组件处报告。
  int rc = clint_.initialize(space, mode);
  if (rc != 0) return rc;
  rc = uart_.initialize(space, logger, mode);
  if (rc != 0) return rc;
  rc = spi_.initialize(space, mode);
  if (rc != 0) return rc;
  rc = gpio_.initialize(space, mode);
  if (rc != 0) return rc;
  rc = ps2_.initialize(space, mode);
  if (rc != 0) return rc;
  rc = vga_.initialize(space, mode);
  if (rc != 0) return rc;
  mode_ = mode;
  reset();
  return 0;
}

void DeviceManager::reset() noexcept {
  if (mode_ == DeviceMode::kReplayOnly) return;
  clint_.reset();
  uart_.reset();
  spi_.reset();
  gpio_.reset();
  ps2_.reset();
  vga_.reset();
}

bool DeviceManager::update() noexcept {
  if (mode_ != DeviceMode::kFunctional) return false;
  // mtime 的单位是退休指令；它不受宿主 GUI 的 60 Hz 刷新节拍门控。
  clint_.update();
#if CONFIG_HAS_DEVICE_PS2 || CONFIG_HAS_DEVICE_VGA
  constexpr auto kUpdatePeriod = std::chrono::microseconds{1000000 / 60};
  const auto now = std::chrono::steady_clock::now();
  if (now - last_update_ < kUpdatePeriod) return false;
  last_update_ = now;

  vga_.update();
  bool quit_requested = false;
  SDL_Event event;
  while (SDL_PollEvent(&event)) {
    switch (event.type) {
      case SDL_QUIT:
        quit_requested = true;
        break;
      case SDL_WINDOWEVENT:
        if (event.window.event == SDL_WINDOWEVENT_CLOSE) {
          quit_requested = true;
        }
        break;
      case SDL_KEYDOWN:
      case SDL_KEYUP:
        ps2_.enqueueKey(static_cast<std::uint32_t>(event.key.keysym.scancode),
                        event.type == SDL_KEYDOWN);
        break;
      default:
        break;
    }
  }
  return quit_requested;
#else
  return false;
#endif
}

}  // namespace nemu::device
