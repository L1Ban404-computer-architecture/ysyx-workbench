#pragma once

#include <cstdint>

namespace ysyx_soc {

/** 一条由 RTL 调试口提交、尚未转换为 runner ABI 的退休事件。 */
struct RetireEvent {
  std::uint32_t pc = 0;
  std::uint32_t instr = 0;
  std::uint64_t instid = 0;
  bool gpr_we = false;
  std::uint8_t gpr_waddr = 0;
  std::uint32_t gpr_wdata = 0;
  std::uint8_t mem_op = 0;
  std::uint8_t mem_size = 0;
  std::uint32_t mem_addr = 0;
  std::uint32_t mem_data = 0;
  bool redirect_valid = false;
  std::uint32_t redirect_target = 0;
  std::uint32_t mstatus = 0;
  std::uint32_t mtvec = 0;
  std::uint32_t mepc = 0;
  std::uint32_t mcause = 0;
  std::uint32_t mtval = 0;

};

/** 实时 RTL 性能计数器，字段可随 ysyx-soc model 独立演进。 */
// Order must match riscv_debug_pkg::perf_class_e.
inline constexpr unsigned kPerfClassCount = 7;
struct ClassPerformanceCounters {
  std::uint64_t instret_count = 0;
  std::uint64_t id_local_stall_cycle_count = 0;
  std::uint64_t ex_local_stall_cycle_count = 0;
  std::uint64_t mem_local_stall_cycle_count = 0;
  std::uint64_t wb_local_stall_cycle_count = 0;
};
struct MemoryPerformanceCounters {
  std::uint64_t response_count = 0;
  std::uint64_t latency_cycle_sum = 0;
  std::uint64_t request_stall_cycle_count = 0;
  std::uint64_t response_stall_cycle_count = 0;
};
struct CachePerformanceCounters {
  std::uint64_t request_count = 0;
  std::uint64_t hit_count = 0;
  std::uint64_t hit_response_count = 0;
  std::uint64_t hit_latency_cycle_sum = 0;
  std::uint64_t miss_response_count = 0;
  std::uint64_t miss_latency_cycle_sum = 0;
};
struct PerformanceCounters {
  std::uint64_t cycle_count = 0;
  std::uint64_t instret_count = 0;
  std::uint64_t redirect_count = 0;
  std::uint64_t if_local_stall_cycle_count = 0;
  ClassPerformanceCounters classes[kPerfClassCount]{};
  MemoryPerformanceCounters imem{};
  MemoryPerformanceCounters dmem{};
  CachePerformanceCounters icache{};
};

}  // namespace ysyx_soc
