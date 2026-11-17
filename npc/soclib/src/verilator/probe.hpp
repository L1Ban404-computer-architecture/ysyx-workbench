#pragma once

class Vtop;

namespace ysyx_soc {

struct RetireEvent;
struct PerformanceCounters;

namespace rtl_probe {

bool sampleRetire(const Vtop &, RetireEvent *) noexcept;
bool samplePerformanceCounters(const Vtop &, PerformanceCounters *) noexcept;

}  // namespace rtl_probe
}  // namespace ysyx_soc
