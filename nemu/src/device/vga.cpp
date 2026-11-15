#include "device/vga.hpp"

#include <cerrno>
#include <cstdio>
#include <new>

#include "core/platform_config.hpp"
#include "device/replay_mmio.hpp"

#if CONFIG_HAS_DEVICE_VGA
#include <SDL.h>
#endif

namespace nemu::device {
namespace {
constexpr std::uint32_t kScreenWidth = 640;
constexpr std::uint32_t kScreenHeight = 480;
constexpr std::uint32_t kBytesPerPixel = sizeof(std::uint32_t);
constexpr std::uint64_t kVisibleFramebufferSize =
    std::uint64_t{kScreenWidth} * kScreenHeight * kBytesPerPixel;
constexpr Word kControlValue = (kScreenWidth << 16) | kScreenHeight;

constexpr bool offsetFits(std::uint64_t size, std::uint64_t offset,
                          std::uint64_t width) noexcept {
  return width > 0 && offset <= size && width <= size - offset;
}

constexpr bool rangesOverlap(std::uint64_t lhs_offset,
                             std::uint64_t lhs_size,
                             std::uint64_t rhs_offset,
                             std::uint64_t rhs_size) noexcept {
  return lhs_offset < rhs_offset + rhs_size &&
         rhs_offset < lhs_offset + lhs_size;
}

constexpr bool byteInRegister(std::uint32_t offset,
                              std::uint32_t register_offset) noexcept {
  return offset >= register_offset && offset - register_offset < sizeof(Word);
}

#if CONFIG_HAS_DEVICE_VGA
void reportSdlError(const char *operation) noexcept {
  std::fprintf(stderr, "riscv-nemu VGA: %s failed: %s\n", operation,
               SDL_GetError());
}
#endif
}  // namespace

struct Vga::Impl {
#if CONFIG_HAS_DEVICE_VGA
  SDL_Window *window = nullptr;
  SDL_Renderer *renderer = nullptr;
  SDL_Texture *texture = nullptr;
  bool video_initialized = false;

  ~Impl() {
    if (texture != nullptr) SDL_DestroyTexture(texture);
    if (renderer != nullptr) SDL_DestroyRenderer(renderer);
    if (window != nullptr) SDL_DestroyWindow(window);
    if (video_initialized) SDL_QuitSubSystem(SDL_INIT_VIDEO);
  }

  bool present(const void *framebuffer) noexcept {
    if (SDL_UpdateTexture(texture, nullptr, framebuffer,
                          kScreenWidth * kBytesPerPixel) != 0) {
      return false;
    }
    if (SDL_RenderClear(renderer) != 0) return false;
    if (SDL_RenderCopy(renderer, texture, nullptr, nullptr) != 0) return false;
    SDL_RenderPresent(renderer);
    return true;
  }
#else
  ~Impl() = default;
#endif
};

Vga::Vga() = default;
Vga::~Vga() = default;

memory::AccessStatus Vga::read(Vga &vga, std::uint32_t offset, unsigned len,
                               Word *data) noexcept {
  *data = 0;
  for (unsigned i = 0; i < len; ++i) {
    const std::uint32_t byte_offset = offset + i;
    std::uint8_t byte = 0;
    if (byteInRegister(byte_offset, CONFIG_DEVICE_VGA_CONTROL_OFFSET)) {
      const unsigned shift =
          (byte_offset - CONFIG_DEVICE_VGA_CONTROL_OFFSET) * 8;
      byte = static_cast<std::uint8_t>(kControlValue >> shift);
    } else if (byteInRegister(byte_offset, CONFIG_DEVICE_VGA_SYNC_OFFSET)) {
      const Word value = vga.sync_pending_ ? 1 : 0;
      const unsigned shift =
          (byte_offset - CONFIG_DEVICE_VGA_SYNC_OFFSET) * 8;
      byte = static_cast<std::uint8_t>(value >> shift);
    } else {
      byte = static_cast<std::uint8_t>(vga.bytes_.read(byte_offset, 1));
    }
    *data |= static_cast<Word>(byte) << (8 * i);
  }
  return memory::AccessStatus::kOk;
}

memory::AccessStatus Vga::write(Vga &vga, std::uint32_t offset, unsigned len,
                                Word data) noexcept {
  bool sync_touched = false;
  bool sync_nonzero = false;
  for (unsigned i = 0; i < len; ++i) {
    const std::uint32_t byte_offset = offset + i;
    const std::uint8_t byte = static_cast<std::uint8_t>(data >> (8 * i));
    if (byteInRegister(byte_offset, CONFIG_DEVICE_VGA_CONTROL_OFFSET)) {
      continue;
    }
    if (byteInRegister(byte_offset, CONFIG_DEVICE_VGA_SYNC_OFFSET)) {
      sync_touched = true;
      sync_nonzero |= byte != 0;
      continue;
    }
    vga.bytes_.write(byte_offset, 1, byte);
  }
  if (sync_touched) vga.sync_pending_ = sync_nonzero;
  return memory::AccessStatus::kOk;
}

int Vga::initialize(memory::AddressSpace &space, DeviceMode mode) noexcept {
#if CONFIG_HAS_DEVICE_VGA
  constexpr std::uint64_t framebuffer_offset =
      CONFIG_DEVICE_VGA_FRAMEBUFFER_OFFSET;
  constexpr std::uint64_t control_offset = CONFIG_DEVICE_VGA_CONTROL_OFFSET;
  constexpr std::uint64_t sync_offset = CONFIG_DEVICE_VGA_SYNC_OFFSET;
  if ((framebuffer_offset % alignof(Word)) != 0 ||
      (control_offset % alignof(Word)) != 0 ||
      (sync_offset % alignof(Word)) != 0 ||
      !offsetFits(CONFIG_DEVICE_VGA_SIZE, framebuffer_offset,
                  kVisibleFramebufferSize) ||
      !offsetFits(CONFIG_DEVICE_VGA_SIZE, control_offset, sizeof(Word)) ||
      !offsetFits(CONFIG_DEVICE_VGA_SIZE, sync_offset, sizeof(Word)) ||
      rangesOverlap(framebuffer_offset, kVisibleFramebufferSize,
                    control_offset, sizeof(Word)) ||
      rangesOverlap(framebuffer_offset, kVisibleFramebufferSize, sync_offset,
                    sizeof(Word)) ||
      rangesOverlap(control_offset, sizeof(Word), sync_offset, sizeof(Word))) {
    return EINVAL;
  }

  constexpr unsigned permissions =
      memory::Permission::kRead | memory::Permission::kWrite;
  if (mode == DeviceMode::kReplayOnly) {
    return space.map<Vga, replayRead<Vga>, replayWrite<Vga>>(
        CONFIG_DEVICE_VGA_BASE, CONFIG_DEVICE_VGA_SIZE, permissions,
        memory::RegionKind::kMmio, *this);
  }
  int rc = bytes_.allocate(CONFIG_DEVICE_VGA_SIZE);
  if (rc != 0) return rc;
  rc = space.map<Vga, read, write>(
      CONFIG_DEVICE_VGA_BASE, CONFIG_DEVICE_VGA_SIZE,
      permissions, memory::RegionKind::kMmio, *this);
  if (rc != 0) return rc;

  impl_.reset(new (std::nothrow) Impl);
  if (impl_ == nullptr) return ENOMEM;
  if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) {
    reportSdlError("SDL_InitSubSystem");
    return EIO;
  }
  impl_->video_initialized = true;
  impl_->window = SDL_CreateWindow(
      "RISCV-NEMU VGA", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
      kScreenWidth, kScreenHeight, SDL_WINDOW_SHOWN);
  if (impl_->window == nullptr) {
    reportSdlError("SDL_CreateWindow");
    return EIO;
  }
  // framebuffer 只是 60 Hz 的 2D 纹理提交；强制软件后端可避免 SDL 默认
  // 探测 OpenGL 时因宿主 GLX 不可用而在返回错误码前触发 X11 致命错误。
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
  (void)mode;
  return 0;
#endif
}

void Vga::reset() noexcept {
#if CONFIG_HAS_DEVICE_VGA
  bytes_.clear();
  sync_pending_ = false;
  if (impl_ != nullptr &&
      !impl_->present(bytes_.data() + CONFIG_DEVICE_VGA_FRAMEBUFFER_OFFSET)) {
    reportSdlError("screen reset");
  }
#endif
}

void Vga::update() noexcept {
#if CONFIG_HAS_DEVICE_VGA
  if (impl_ != nullptr && sync_pending_) {
    if (!impl_->present(bytes_.data() + CONFIG_DEVICE_VGA_FRAMEBUFFER_OFFSET)) {
      reportSdlError("screen update");
    }
    sync_pending_ = false;
  }
#endif
}

}  // namespace nemu::device
