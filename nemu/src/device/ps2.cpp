#include "device/ps2.hpp"

#include <cerrno>
#include <cstdio>

#include "core/platform_config.hpp"
#include "device/replay_mmio.hpp"

#if CONFIG_HAS_DEVICE_PS2
#include <SDL.h>
#endif

namespace nemu::device {
namespace {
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

#if CONFIG_HAS_DEVICE_PS2
struct Set2Code {
  std::uint8_t code = 0;
  bool extended = false;
};

constexpr Set2Code translateScancode(std::uint32_t scancode) noexcept {
  switch (scancode) {
    case SDL_SCANCODE_ESCAPE: return {0x76, false};
    case SDL_SCANCODE_F1: return {0x05, false};
    case SDL_SCANCODE_F2: return {0x06, false};
    case SDL_SCANCODE_F3: return {0x04, false};
    case SDL_SCANCODE_F4: return {0x0c, false};
    case SDL_SCANCODE_F5: return {0x03, false};
    case SDL_SCANCODE_F6: return {0x0b, false};
    case SDL_SCANCODE_F7: return {0x83, false};
    case SDL_SCANCODE_F8: return {0x0a, false};
    case SDL_SCANCODE_F9: return {0x01, false};
    case SDL_SCANCODE_F10: return {0x09, false};
    case SDL_SCANCODE_F11: return {0x78, false};
    case SDL_SCANCODE_F12: return {0x07, false};
    case SDL_SCANCODE_GRAVE: return {0x0e, false};
    case SDL_SCANCODE_1: return {0x16, false};
    case SDL_SCANCODE_2: return {0x1e, false};
    case SDL_SCANCODE_3: return {0x26, false};
    case SDL_SCANCODE_4: return {0x25, false};
    case SDL_SCANCODE_5: return {0x2e, false};
    case SDL_SCANCODE_6: return {0x36, false};
    case SDL_SCANCODE_7: return {0x3d, false};
    case SDL_SCANCODE_8: return {0x3e, false};
    case SDL_SCANCODE_9: return {0x46, false};
    case SDL_SCANCODE_0: return {0x45, false};
    case SDL_SCANCODE_MINUS: return {0x4e, false};
    case SDL_SCANCODE_EQUALS: return {0x55, false};
    case SDL_SCANCODE_BACKSPACE: return {0x66, false};
    case SDL_SCANCODE_TAB: return {0x0d, false};
    case SDL_SCANCODE_Q: return {0x15, false};
    case SDL_SCANCODE_W: return {0x1d, false};
    case SDL_SCANCODE_E: return {0x24, false};
    case SDL_SCANCODE_R: return {0x2d, false};
    case SDL_SCANCODE_T: return {0x2c, false};
    case SDL_SCANCODE_Y: return {0x35, false};
    case SDL_SCANCODE_U: return {0x3c, false};
    case SDL_SCANCODE_I: return {0x43, false};
    case SDL_SCANCODE_O: return {0x44, false};
    case SDL_SCANCODE_P: return {0x4d, false};
    case SDL_SCANCODE_LEFTBRACKET: return {0x54, false};
    case SDL_SCANCODE_RIGHTBRACKET: return {0x5b, false};
    case SDL_SCANCODE_BACKSLASH: return {0x5d, false};
    case SDL_SCANCODE_CAPSLOCK: return {0x58, false};
    case SDL_SCANCODE_A: return {0x1c, false};
    case SDL_SCANCODE_S: return {0x1b, false};
    case SDL_SCANCODE_D: return {0x23, false};
    case SDL_SCANCODE_F: return {0x2b, false};
    case SDL_SCANCODE_G: return {0x34, false};
    case SDL_SCANCODE_H: return {0x33, false};
    case SDL_SCANCODE_J: return {0x3b, false};
    case SDL_SCANCODE_K: return {0x42, false};
    case SDL_SCANCODE_L: return {0x4b, false};
    case SDL_SCANCODE_SEMICOLON: return {0x4c, false};
    case SDL_SCANCODE_APOSTROPHE: return {0x52, false};
    case SDL_SCANCODE_RETURN: return {0x5a, false};
    case SDL_SCANCODE_LSHIFT: return {0x12, false};
    case SDL_SCANCODE_Z: return {0x1a, false};
    case SDL_SCANCODE_X: return {0x22, false};
    case SDL_SCANCODE_C: return {0x21, false};
    case SDL_SCANCODE_V: return {0x2a, false};
    case SDL_SCANCODE_B: return {0x32, false};
    case SDL_SCANCODE_N: return {0x31, false};
    case SDL_SCANCODE_M: return {0x3a, false};
    case SDL_SCANCODE_COMMA: return {0x41, false};
    case SDL_SCANCODE_PERIOD: return {0x49, false};
    case SDL_SCANCODE_SLASH: return {0x4a, false};
    case SDL_SCANCODE_RSHIFT: return {0x59, false};
    case SDL_SCANCODE_LCTRL: return {0x14, false};
    case SDL_SCANCODE_APPLICATION: return {0x2f, true};
    case SDL_SCANCODE_LALT: return {0x11, false};
    case SDL_SCANCODE_SPACE: return {0x29, false};
    case SDL_SCANCODE_RALT: return {0x11, true};
    case SDL_SCANCODE_RCTRL: return {0x14, true};
    case SDL_SCANCODE_UP: return {0x75, true};
    case SDL_SCANCODE_DOWN: return {0x72, true};
    case SDL_SCANCODE_LEFT: return {0x6b, true};
    case SDL_SCANCODE_RIGHT: return {0x74, true};
    case SDL_SCANCODE_INSERT: return {0x70, true};
    case SDL_SCANCODE_DELETE: return {0x71, true};
    case SDL_SCANCODE_HOME: return {0x6c, true};
    case SDL_SCANCODE_END: return {0x69, true};
    case SDL_SCANCODE_PAGEUP: return {0x7d, true};
    case SDL_SCANCODE_PAGEDOWN: return {0x7a, true};
    default: return {};
  }
}

void reportSdlError(const char *operation) noexcept {
  std::fprintf(stderr, "riscv-nemu PS/2: %s failed: %s\n", operation,
               SDL_GetError());
}
#endif
}  // namespace

Ps2::~Ps2() {
#if CONFIG_HAS_DEVICE_PS2
  if (events_initialized_) SDL_QuitSubSystem(SDL_INIT_EVENTS);
#endif
}

memory::AccessStatus Ps2::read(Ps2 &ps2, std::uint32_t offset, unsigned len,
                               Word *data) noexcept {
  *data = 0;
  if (byteInRegister(offset, CONFIG_DEVICE_PS2_DATA_OFFSET)) {
    const Word scancode = ps2.pop();
    const unsigned shift =
        (offset - CONFIG_DEVICE_PS2_DATA_OFFSET) * 8;
    const Word value = scancode >> shift;
    const Word mask = len == sizeof(Word)
                          ? UINT32_MAX
                          : (Word{1} << (len * 8)) - 1;
    *data = value & mask;
  }
  return memory::AccessStatus::kOk;
}

memory::AccessStatus Ps2::write(Ps2 &, std::uint32_t, unsigned,
                                Word) noexcept {
  // ysyxSoC 的数据和保留寄存器均为只读行为；写事务正常完成但不改变状态。
  return memory::AccessStatus::kOk;
}

int Ps2::initialize(memory::AddressSpace &space, DeviceMode mode) noexcept {
#if CONFIG_HAS_DEVICE_PS2
  constexpr std::uint64_t data_offset = CONFIG_DEVICE_PS2_DATA_OFFSET;
  constexpr std::uint64_t status_offset = CONFIG_DEVICE_PS2_STATUS_OFFSET;
  if ((data_offset % alignof(Word)) != 0 ||
      (status_offset % alignof(Word)) != 0 ||
      !offsetFits(CONFIG_DEVICE_PS2_SIZE, data_offset, sizeof(Word)) ||
      !offsetFits(CONFIG_DEVICE_PS2_SIZE, status_offset, sizeof(Word)) ||
      rangesOverlap(data_offset, sizeof(Word), status_offset, sizeof(Word))) {
    return EINVAL;
  }
  constexpr unsigned permissions =
      memory::Permission::kRead | memory::Permission::kWrite;
  if (mode == DeviceMode::kReplayOnly) {
    return space.map<Ps2, replayRead<Ps2>, replayWrite<Ps2>>(
        CONFIG_DEVICE_PS2_BASE, CONFIG_DEVICE_PS2_SIZE, permissions,
        memory::RegionKind::kMmio, *this);
  }
  const int rc = space.map<Ps2, read, write>(
      CONFIG_DEVICE_PS2_BASE, CONFIG_DEVICE_PS2_SIZE,
      permissions, memory::RegionKind::kMmio, *this);
  if (rc != 0) return rc;
  if (SDL_InitSubSystem(SDL_INIT_EVENTS) != 0) {
    reportSdlError("SDL_InitSubSystem");
    return EIO;
  }
  events_initialized_ = true;
  reset();
  return 0;
#else
  (void)space;
  (void)mode;
  return 0;
#endif
}

void Ps2::reset() noexcept {
  fifo_.fill(0);
  read_position_ = 0;
  write_position_ = 0;
  count_ = 0;
}

void Ps2::enqueueKey(std::uint32_t scancode, bool keydown) noexcept {
#if CONFIG_HAS_DEVICE_PS2
  const Set2Code key = translateScancode(scancode);
  if (key.code == 0) return;
  if (key.extended) push(0xe0);
  if (!keydown) push(0xf0);
  push(key.code);
#else
  (void)scancode;
  (void)keydown;
#endif
}

void Ps2::push(std::uint8_t scancode) noexcept {
  if (count_ == fifo_.size()) return;
  fifo_[write_position_] = scancode;
  write_position_ = (write_position_ + 1) % fifo_.size();
  ++count_;
}

std::uint8_t Ps2::pop() noexcept {
  if (count_ == 0) return 0;
  const std::uint8_t scancode = fifo_[read_position_];
  read_position_ = (read_position_ + 1) % fifo_.size();
  --count_;
  return scancode;
}

}  // namespace nemu::device
