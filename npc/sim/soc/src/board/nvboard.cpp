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

int SDLCALL NvboardFrontend::filterEvent(void *data, SDL_Event *event) {
  auto *self = static_cast<NvboardFrontend *>(data);
  if (event != nullptr &&
      (event->type == SDL_QUIT ||
       (event->type == SDL_WINDOWEVENT &&
        event->window.event == SDL_WINDOWEVENT_CLOSE))) {
    self->quit_requested_.store(true, std::memory_order_relaxed);
    return 0;
  }
  if (self->previous_filter_ != nullptr)
    return self->previous_filter_(self->previous_filter_data_, event);
  return 1;
}

void NvboardFrontend::installFilter() noexcept {
  SDL_EventFilter filter = nullptr;
  void *data = nullptr;
  if (SDL_GetEventFilter(&filter, &data) == SDL_TRUE) {
    previous_filter_ = filter;
    previous_filter_data_ = data;
  }
  SDL_SetEventFilter(&NvboardFrontend::filterEvent, this);
  filter_installed_ = true;
}

void NvboardFrontend::restoreFilter() noexcept {
  if (!filter_installed_)
    return;
  SDL_EventFilter filter = nullptr;
  void *data = nullptr;
  if (SDL_GetEventFilter(&filter, &data) == SDL_TRUE &&
      filter == &NvboardFrontend::filterEvent && data == this)
    SDL_SetEventFilter(previous_filter_, previous_filter_data_);
  filter_installed_ = false;
}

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
