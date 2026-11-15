#include "device/vga.hpp"

#include <cerrno>
#include <cstdio>
#include <new>

#include <rv_contract.h>

#if CONFIG_HAS_DEVICE_VGA
#include <SDL.h>
#endif

namespace mini_soc::device {
namespace {

constexpr std::uint32_t kScreenWidth = 640;
constexpr std::uint32_t kScreenHeight = 480;
constexpr std::uint32_t kBytesPerPixel = sizeof(std::uint32_t);
constexpr std::uint32_t kControlValue =
    (kScreenWidth << 16) | kScreenHeight;

constexpr bool byteInRegister(std::uint32_t offset,
                              std::uint32_t register_offset) noexcept {
  return offset >= register_offset &&
         offset - register_offset < sizeof(std::uint32_t);
}

#if CONFIG_HAS_DEVICE_VGA
void reportSdlError(const char *operation) noexcept {
  std::fprintf(stderr, "mini-soc VGA: %s failed: %s\n", operation,
               SDL_GetError());
}
#endif

} // namespace

struct Vga::Impl {
#if CONFIG_HAS_DEVICE_VGA
  SDL_Window *window = nullptr;
  SDL_Renderer *renderer = nullptr;
  SDL_Texture *texture = nullptr;
  bool video_initialized = false;

  ~Impl() {
    if (texture != nullptr)
      SDL_DestroyTexture(texture);
    if (renderer != nullptr)
      SDL_DestroyRenderer(renderer);
    if (window != nullptr)
      SDL_DestroyWindow(window);
    if (video_initialized)
      SDL_QuitSubSystem(SDL_INIT_VIDEO);
  }

  bool present(const void *framebuffer) noexcept {
    if (SDL_UpdateTexture(texture, nullptr, framebuffer,
                          kScreenWidth * kBytesPerPixel) != 0)
      return false;
    if (SDL_RenderClear(renderer) != 0)
      return false;
    if (SDL_RenderCopy(renderer, texture, nullptr, nullptr) != 0)
      return false;
    SDL_RenderPresent(renderer);
    return true;
  }
#else
  ~Impl() = default;
#endif
};

Vga::Vga() = default;
Vga::~Vga() = default;

int Vga::initialize(memory::AddressSpace &space) noexcept {
#if CONFIG_HAS_DEVICE_VGA
  int rc = allocate(CONFIG_DEVICE_VGA_SIZE);
  if (rc != 0)
    return rc;
  constexpr unsigned permissions =
      memory::Permission::kRead | memory::Permission::kWrite;
  rc = space.map<Vga, readDevice, writeDevice>(
      CONFIG_DEVICE_VGA_BASE, CONFIG_DEVICE_VGA_SIZE, permissions,
      bus::RegionKind::kMmio, *this);
  if (rc != 0)
    return rc;

  impl_.reset(new (std::nothrow) Impl);
  if (impl_ == nullptr)
    return ENOMEM;
  if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) {
    reportSdlError("SDL_InitSubSystem");
    return EIO;
  }
  impl_->video_initialized = true;
  impl_->window = SDL_CreateWindow(
      "mini-soc VGA", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
      kScreenWidth, kScreenHeight, SDL_WINDOW_SHOWN);
  if (impl_->window == nullptr) {
    reportSdlError("SDL_CreateWindow");
    return EIO;
  }
  impl_->renderer =
      SDL_CreateRenderer(impl_->window, -1, SDL_RENDERER_SOFTWARE);
  if (impl_->renderer == nullptr) {
    reportSdlError("SDL_CreateRenderer");
    return EIO;
  }
  impl_->texture = SDL_CreateTexture(
      impl_->renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC,
      kScreenWidth, kScreenHeight);
  if (impl_->texture == nullptr) {
    reportSdlError("SDL_CreateTexture");
    return EIO;
  }
  if (SDL_SetRenderDrawColor(impl_->renderer, 0, 0, 0, 0xff) != 0) {
    reportSdlError("SDL_SetRenderDrawColor");
    return EIO;
  }
  if (!impl_->present(bytes_.data() + CONFIG_DEVICE_VGA_FRAMEBUFFER_OFFSET)) {
    reportSdlError("initial screen update");
    return EIO;
  }
  return 0;
#else
  (void)space;
  return 0;
#endif
}

bus::AccessStatus Vga::readDevice(Vga &vga, std::uint32_t offset,
                                  bus::TransferSize size,
                                  std::uint32_t *data) noexcept {
  *data = 0;
  const unsigned bytes = bus::transferBytes(size);
  for (unsigned lane = 0; lane < bytes; ++lane) {
    const std::uint32_t byte_offset = offset + lane;
    std::uint8_t byte = 0;
    if (byteInRegister(byte_offset, CONFIG_DEVICE_VGA_CONTROL_OFFSET)) {
      const unsigned shift =
          8 * (byte_offset - CONFIG_DEVICE_VGA_CONTROL_OFFSET);
      byte = static_cast<std::uint8_t>(kControlValue >> shift);
    } else if (byteInRegister(byte_offset,
                              CONFIG_DEVICE_VGA_SYNC_OFFSET)) {
      const std::uint32_t value = vga.sync_pending_ ? 1u : 0u;
      const unsigned shift =
          8 * (byte_offset - CONFIG_DEVICE_VGA_SYNC_OFFSET);
      byte = static_cast<std::uint8_t>(value >> shift);
    } else {
      byte = static_cast<std::uint8_t>(vga.value(byte_offset,
                                                 bus::TransferSize::kByte));
    }
    *data |= static_cast<std::uint32_t>(byte) << (8 * lane);
  }
  return bus::AccessStatus::kOk;
}
bus::AccessStatus Vga::writeDevice(Vga &vga, std::uint32_t offset,
                                   bus::TransferSize size,
                                   std::uint32_t data,
                                   std::uint8_t strobes) noexcept {
  bool sync_touched = false;
  bool sync_nonzero = false;
  std::uint8_t backing_strobes = 0;
  const unsigned bytes = bus::transferBytes(size);
  for (unsigned lane = 0; lane < bytes; ++lane) {
    if ((strobes & (1u << lane)) == 0)
      continue;
    const std::uint32_t byte_offset = offset + lane;
    if (byteInRegister(byte_offset, CONFIG_DEVICE_VGA_CONTROL_OFFSET))
      continue;
    if (byteInRegister(byte_offset, CONFIG_DEVICE_VGA_SYNC_OFFSET)) {
      sync_touched = true;
      sync_nonzero |= static_cast<std::uint8_t>(data >> (8 * lane)) != 0;
      continue;
    }
    backing_strobes |= static_cast<std::uint8_t>(1u << lane);
  }
  if (backing_strobes != 0)
    vga.setWord(offset, data, backing_strobes);
  if (sync_touched)
    vga.sync_pending_ = sync_nonzero;
  return bus::AccessStatus::kOk;
}

void Vga::reset() noexcept {
#if CONFIG_HAS_DEVICE_VGA
  clear();
  sync_pending_ = false;
  if (impl_ != nullptr &&
      !impl_->present(bytes_.data() + CONFIG_DEVICE_VGA_FRAMEBUFFER_OFFSET))
    reportSdlError("screen reset");
#endif
}

void Vga::update() noexcept {
#if CONFIG_HAS_DEVICE_VGA
  if (impl_ == nullptr)
    return;

  if (sync_pending_) {
    if (!impl_->present(bytes_.data() + CONFIG_DEVICE_VGA_FRAMEBUFFER_OFFSET))
      reportSdlError("screen update");
    sync_pending_ = false;
  }
#endif
}

} // namespace mini_soc::device
