#include "device/clint.hpp"

#include <cerrno>

#include <rv_contract.h>

namespace mini_soc::device {

bus::AccessStatus Clint::read(Clint &clint, std::uint32_t offset,
                              bus::TransferSize size,
                              std::uint32_t *data) noexcept {
#if CONFIG_HAS_DEVICE_CLINT
  if (size != bus::TransferSize::kWord)
    return bus::AccessStatus::kDeviceRejected;
  if (offset == CONFIG_DEVICE_CLINT_MTIME_OFFSET) {
    *data = static_cast<std::uint32_t>(clint.mtime_);
    return bus::AccessStatus::kOk;
  }
  if (offset == CONFIG_DEVICE_CLINT_MTIME_OFFSET + sizeof(std::uint32_t)) {
    *data = static_cast<std::uint32_t>(clint.mtime_ >> 32);
    return bus::AccessStatus::kOk;
  }
#else
  (void)clint;
  (void)offset;
  (void)size;
  (void)data;
#endif
  return bus::AccessStatus::kDeviceRejected;
}

int Clint::initialize(memory::AddressSpace &space) noexcept {
#if CONFIG_HAS_DEVICE_CLINT
  constexpr std::uint64_t kMtimeAddress =
      std::uint64_t{CONFIG_DEVICE_CLINT_BASE} +
      CONFIG_DEVICE_CLINT_MTIME_OFFSET;
  if (!mini_soc::config::fits(CONFIG_DEVICE_CLINT_SIZE,
                              CONFIG_DEVICE_CLINT_MTIME_OFFSET,
                              sizeof(std::uint64_t)) ||
      kMtimeAddress % sizeof(std::uint32_t) != 0)
    return EINVAL;
  constexpr unsigned permissions =
      static_cast<unsigned>(memory::Permission::kRead);
  return space.map<Clint, read, nullptr>(
      CONFIG_DEVICE_CLINT_BASE, CONFIG_DEVICE_CLINT_SIZE, permissions,
      bus::RegionKind::kMmio, *this);
#else
  (void)space;
  return 0;
#endif
}

} // namespace mini_soc::device
