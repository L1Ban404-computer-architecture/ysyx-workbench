#include "device/clint.hpp"

#include <cerrno>

#include "core/platform_config.hpp"

namespace nemu::device {
namespace {

constexpr bool offsetFits(std::uint64_t size, std::uint64_t offset,
                          std::uint64_t width) noexcept {
  return width != 0 && offset <= size && width <= size - offset;
}

}  // namespace

memory::AccessStatus Clint::read(Clint &clint, std::uint32_t offset,
                                 unsigned len, Word *data) noexcept {
#if CONFIG_HAS_DEVICE_CLINT
  // riscv-core 的 RV32 总线只允许分别读取 mtime 的低、高 32 位。
  if (len != sizeof(std::uint32_t)) {
    return memory::AccessStatus::kDeviceRejected;
  }
  if (offset == CONFIG_DEVICE_CLINT_MTIME_OFFSET) {
    *data = static_cast<Word>(clint.mtime_);
    return memory::AccessStatus::kOk;
  }
  if (offset == CONFIG_DEVICE_CLINT_MTIME_OFFSET + sizeof(std::uint32_t)) {
    *data = static_cast<Word>(clint.mtime_ >> 32);
    return memory::AccessStatus::kOk;
  }
#else
  (void)clint;
  (void)offset;
  (void)len;
  (void)data;
#endif
  return memory::AccessStatus::kDeviceRejected;
}

int Clint::initialize(memory::AddressSpace &space, DeviceMode mode) noexcept {
#if CONFIG_HAS_DEVICE_CLINT
  constexpr std::uint64_t kMtimeAddress =
      std::uint64_t{CONFIG_DEVICE_CLINT_BASE} +
      CONFIG_DEVICE_CLINT_MTIME_OFFSET;
  if (!offsetFits(CONFIG_DEVICE_CLINT_SIZE,
                  CONFIG_DEVICE_CLINT_MTIME_OFFSET,
                  sizeof(std::uint64_t)) ||
      kMtimeAddress % sizeof(std::uint32_t) != 0) {
    return EINVAL;
  }

  functional_ = mode == DeviceMode::kFunctional;
  constexpr unsigned kRead =
      static_cast<unsigned>(memory::Permission::kRead);
  // replay 使用同一个无副作用读回调：计数器保持为零，同时仍严格拒绝未定义访问。
  return space.map<Clint, read, nullptr>(
      CONFIG_DEVICE_CLINT_BASE, CONFIG_DEVICE_CLINT_SIZE, kRead,
      memory::RegionKind::kMmio, *this);
#else
  (void)space;
  (void)mode;
  return 0;
#endif
}

void Clint::update() noexcept {
#if CONFIG_HAS_DEVICE_CLINT
  if (functional_) ++mtime_;
#endif
}

}  // namespace nemu::device
