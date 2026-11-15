#include "device/device_manager.hpp"

#include <rv_contract.h>

#include "utils/logger.hpp"

#if CONFIG_HAS_DEVICE_PS2 || CONFIG_HAS_DEVICE_VGA
#include <SDL.h>
#endif

namespace mini_soc::device {

int DeviceManager::initialize(memory::AddressSpace &space,
                              utils::Logger &logger) noexcept {
  // 固定顺序使初始化失败位置和地址空间布局在不同构建中保持确定。
  int rc = clint_.initialize(space);
  if (rc != 0)
    return rc;
  rc = uart_.initialize(space, logger);
  if (rc != 0)
    return rc;
  rc = spi_.initialize(space);
  if (rc != 0)
    return rc;
  rc = gpio_.initialize(space);
  if (rc != 0)
    return rc;
  rc = ps2_.initialize(space);
  if (rc != 0)
    return rc;
  rc = vga_.initialize(space);
  if (rc != 0)
    return rc;
  reset();
  return 0;
}

void DeviceManager::reset() noexcept {
  // reset 不重新 map，AddressSpace 中的 context 指针始终有效。
  clint_.reset();
  uart_.reset();
  spi_.reset();
  gpio_.reset();
  ps2_.reset();
  vga_.reset();
}

bool DeviceManager::update() noexcept {
  // 与 NEMU 一致，mtime 的单位是退休指令，不受宿主 GUI 刷新节拍门控。
  clint_.update();
#if CONFIG_HAS_DEVICE_PS2 || CONFIG_HAS_DEVICE_VGA
  constexpr auto kUpdatePeriod = std::chrono::microseconds{1000000 / 60};
  const auto now = std::chrono::steady_clock::now();
  if (now - last_update_ < kUpdatePeriod)
    return false;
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
      if (event.window.event == SDL_WINDOWEVENT_CLOSE)
        quit_requested = true;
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

} // namespace mini_soc::device
