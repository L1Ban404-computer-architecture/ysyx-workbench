#include "device/device_manager.hpp"
namespace mini_soc::device {
int DeviceManager::initialize(memory::AddressSpace &space, utils::Logger &logger) noexcept {
  return uart_.initialize(space, logger);
}
void DeviceManager::reset() noexcept { uart_.reset(); }
}
