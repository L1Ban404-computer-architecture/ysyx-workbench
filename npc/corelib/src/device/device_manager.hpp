#pragma once
#include "device/uart16550.hpp"
namespace mini_soc::utils { class Logger; }
namespace mini_soc::device {
class DeviceManager {
public:
  int initialize(memory::AddressSpace &, utils::Logger &) noexcept;
  void reset() noexcept;
  bool update() noexcept { return false; }
private:
  Uart16550 uart_;
};
}
