#include "performance_report.hpp"

#include <array>
#include <cinttypes>
#include <cstdint>

namespace ysyx_soc::rtl_report {
namespace {

std::array<char, 64> formatRatio(long double numerator, std::uint64_t denominator,
                                bool percent = false) {
  std::array<char, 64> text{'-'};
  if (denominator != 0)
    std::snprintf(text.data(), text.size(), "%.4Lg%s",
                  numerator / denominator * (percent ? 100 : 1), percent ? "%" : "");
  return text;
}

void printInstructionRow(std::FILE *stream, const char *name,
                         std::uint64_t count, std::uint64_t total,
                         long double id, long double ex, long double mem, long double wb) {
  std::fprintf(stream, "%-9s %10s %9s %9s %9s %9s\n", name,
      formatRatio(count, total, true).data(),
      formatRatio(id, count).data(), formatRatio(ex, count).data(),
      formatRatio(mem, count).data(), formatRatio(wb, count).data());
}

void printMemoryRow(std::FILE *stream, const char *name,
                    const MemoryPerformanceCounters &m, std::uint64_t cycles) {
  std::fprintf(stream, "%-9s %14s %14s %14s\n", name,
      formatRatio(m.latency_cycle_sum, m.response_count).data(),
      formatRatio(static_cast<long double>(m.request_stall_cycle_count) * 100, cycles).data(),
      formatRatio(static_cast<long double>(m.response_stall_cycle_count) * 100, cycles).data());
}

void printCacheRow(std::FILE *stream, const char *name,
                   const CachePerformanceCounters &c) {
  std::fprintf(stream, "%-9s %13s %14s %15s\n", name,
      formatRatio(c.hit_count, c.request_count, true).data(),
      formatRatio(c.hit_latency_cycle_sum, c.hit_response_count).data(),
      formatRatio(c.miss_latency_cycle_sum, c.miss_response_count).data());
}

} // namespace

bool printTerminalIpc(std::FILE *stream,
                      const PerformanceCounters &c) noexcept {
  std::fprintf(stream, "ysyx-soc IPC: %s\n", formatRatio(c.instret_count, c.cycle_count).data());
  return std::ferror(stream) == 0;
}

bool printPerformanceLog(std::FILE *stream,
                         const PerformanceCounters &c) noexcept {
  std::fprintf(stream, "ysyx-soc | IPC %s | instret %" PRIu64 " | cycle %" PRIu64
                       " | redirect %" PRIu64 "\n",
      formatRatio(c.instret_count, c.cycle_count).data(),
      c.instret_count, c.cycle_count, c.redirect_count);

  std::fprintf(stream, "\nLocal stall (cyc/inst)\nIF stall %s cyc/inst\n"
                       "%-9s %10s %9s %9s %9s %9s\n",
      formatRatio(c.if_local_stall_cycle_count, c.instret_count).data(),
      "class", "share", "ID", "EX", "MEM", "WB");
  long double id = 0, ex = 0, mem = 0, wb = 0;
  for (const auto &cl : c.classes) {
    id += cl.id_local_stall_cycle_count;
    ex += cl.ex_local_stall_cycle_count;
    mem += cl.mem_local_stall_cycle_count;
    wb += cl.wb_local_stall_cycle_count;
  }
  printInstructionRow(stream, "all", c.instret_count, c.instret_count, id, ex, mem, wb);
  constexpr const char *names[] = {"compute", "load", "store", "branch", "jump", "system", "other"};
  static_assert(sizeof(names) / sizeof(names[0]) == kPerfClassCount);
  for (unsigned i = 0; i < kPerfClassCount; ++i) {
    const auto &cl = c.classes[i];
    if (cl.instret_count == 0) continue;
    printInstructionRow(stream, names[i], cl.instret_count, c.instret_count,
        cl.id_local_stall_cycle_count, cl.ex_local_stall_cycle_count,
        cl.mem_local_stall_cycle_count, cl.wb_local_stall_cycle_count);
  }

  std::fprintf(stream, "\n%-9s %14s %14s %14s\n",
      "Memory", "ready lat(cyc)", "req stall(%)", "rsp stall(%)");
  printMemoryRow(stream, "imem", c.imem, c.cycle_count);
  printMemoryRow(stream, "dmem", c.dmem, c.cycle_count);

  std::fprintf(stream, "\n%-9s %13s %14s %15s\n",
      "Cache", "hit rate", "hit ready(cyc)", "miss ready(cyc)");
  printCacheRow(stream, "icache", c.icache);

  return std::ferror(stream) == 0;
}

} // namespace ysyx_soc::rtl_report
