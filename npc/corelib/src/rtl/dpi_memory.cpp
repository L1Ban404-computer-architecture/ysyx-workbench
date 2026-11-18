#include "rtl/dpi_memory.hpp"

#include <cstdint>

#include "Vtop__Dpi.h"

namespace mini_soc::rtl {
namespace {

thread_local bus::TargetRef active_target;

void complete(const bus::Response &response, unsigned int *rdata,
              svBit *error) noexcept {
  if (rdata != nullptr)
    *rdata = response.error() ? 0 : response.rdata;
  if (error != nullptr)
    *error = response.error() ? 1 : 0;
}

bus::Response reject() noexcept {
  return {0, bus::AccessStatus::kDeviceRejected};
}

} // namespace

DpiTargetScope::DpiTargetScope(bus::TargetRef target) noexcept
    : previous_(active_target) {
  active_target = target;
}

DpiTargetScope::~DpiTargetScope() { active_target = previous_; }

} // namespace mini_soc::rtl

extern "C" void dpi_imem_read_sim(unsigned int addr, unsigned int *rdata,
                                    svBit *error) {
  using namespace mini_soc;
  bus::Request request{};
  request.instruction = true;
  request.size = bus::TransferSize::kWord;
  request.addr = addr;
  const bus::Response response =
      rtl::active_target.context == nullptr ? rtl::reject()
                                            : rtl::active_target(request);
  rtl::complete(response, rdata, error);
}

extern "C" void dpi_dmem_access_sim(unsigned int addr, svBit write,
                                     unsigned char size, unsigned int wdata,
                                     unsigned char wstrb,
                                     unsigned int *rdata, svBit *error) {
  using namespace mini_soc;
  bus::Request request{};
  request.write = write != 0;
  request.size = static_cast<bus::TransferSize>(size);
  request.addr = addr;
  request.wdata = wdata;
  request.wstrb = wstrb;
  const bus::Response response =
      rtl::active_target.context == nullptr ? rtl::reject()
                                            : rtl::active_target(request);
  rtl::complete(response, rdata, error);
}
