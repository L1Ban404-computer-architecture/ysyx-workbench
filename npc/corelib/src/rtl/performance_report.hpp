#pragma once

#include <cstdio>

#include "rtl/get_signals.hpp"

namespace mini_soc::rtl {

/// 向终端输出模型标识和 IPC，不展开其他性能计数器。
bool printTerminalIpc(std::FILE *, const PerformanceCounters &) noexcept;
/// 向独立日志输出紧凑的流水线和访存分析表。
bool printPerformanceLog(std::FILE *, const PerformanceCounters &) noexcept;

} // namespace mini_soc::rtl
