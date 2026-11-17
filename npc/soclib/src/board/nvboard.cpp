#include "nvboard.hpp"

#include <nvboard.h>

#include <cerrno>
#include <cstdlib>

#include "Vtop.h"

void nvboard_bind_all_pins(Vtop *top);

namespace ysyx_soc {
namespace {

std::atomic<bool> nvboard_claimed{false};

}  // namespace

NvboardFrontend::~NvboardFrontend() {
  stop();
  if (reserved_ && !committed_)
    nvboard_claimed.store(false);
}

int NvboardFrontend::reserve() noexcept {
  if (reserved_)
    return EALREADY;
  bool expected = false;
  if (!nvboard_claimed.compare_exchange_strong(expected, true))
    return EBUSY;
  reserved_ = true;
  return 0;
}

int NvboardFrontend::start(Vtop &top) noexcept {
  if (!reserved_)
    return EINVAL;
  if (started_)
    return EALREADY;
  if (std::getenv("NVBOARD_HOME") == nullptr &&
      setenv("NVBOARD_HOME", YSYX_SOC_NVBOARD_HOME, 0) != 0)
    return errno;

  // The assessment uses the official no-gui frontend; SDL still needs a driver.
  if (std::getenv("SDL_VIDEODRIVER") == nullptr)
    setenv("SDL_VIDEODRIVER", "dummy", 0);
  nvboard_bind_all_pins(&top);
  top.externalPins_ps2_clk = 0;
  top.externalPins_ps2_data = 1;
  nvboard_init(1);
  started_ = true;
  committed_ = true;

  return 0;
}

void NvboardFrontend::update() noexcept {
  if (started_)
    nvboard_update();
}

bool NvboardFrontend::quitRequested() const noexcept {
  return quit_requested_.load(std::memory_order_relaxed);
}

void NvboardFrontend::stop() noexcept {
  if (!started_)
    return;

  nvboard_quit();
  started_ = false;
}

}  // namespace ysyx_soc
