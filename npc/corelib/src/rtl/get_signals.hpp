#pragma once

#include <cstdint>

class Vtop;

namespace mini_soc::rtl {

/// 一条已退休指令的调试信息，与 Verilator 生成类型无关。
struct RetireSignals {
  // 基本提交信息。sampleRetire 成功即表示当前周期有效。
  std::uint32_t pc = 0;
  std::uint32_t instr = 0;
  std::uint64_t instid = 0;

  // 整数寄存器写回；gpr_we=false 时地址和数据不产生架构效果。
  bool gpr_we = false;
  std::uint32_t gpr_waddr = 0;
  std::uint32_t gpr_wdata = 0;

  // 本指令已经完成的访存行为，mem_size 保留 RTL 编码，生成退休记录时换算成字节数。
  std::uint8_t mem_op = 0;
  std::uint32_t mem_size = 0;
  std::uint32_t mem_addr = 0;
  std::uint32_t mem_data = 0;

  // 控制流重定向（分支、跳转或异常入口）的下一 PC。
  bool redirect_valid = false;
  std::uint32_t redirect_target = 0;

  // 退休点的机器态 CSR 快照，用于差分比较和影子状态更新。
  std::uint32_t mstatus = 0;
  std::uint32_t mtvec = 0;
  std::uint32_t mepc = 0;
  std::uint32_t mcause = 0;
  std::uint32_t mtval = 0;

};

/// 实时 RTL 性能计数器，字段可随 model 演进而不影响 runner ABI。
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
struct PerformanceCounters {
  std::uint64_t cycle_count = 0;
  std::uint64_t instret_count = 0;
  std::uint64_t redirect_count = 0;
  std::uint64_t if_local_stall_cycle_count = 0;
  ClassPerformanceCounters classes[kPerfClassCount]{};
  MemoryPerformanceCounters imem{};
  MemoryPerformanceCounters dmem{};
};

/// 当前周期存在退休事件时，从 RTL 复制一份完整快照。
bool readRetireSignals(const Vtop &, RetireSignals &) noexcept;
/// 不推进时钟，读取当前 debug_perf_* 实时值。
bool readPerformanceCounters(const Vtop &, PerformanceCounters &) noexcept;

} // namespace mini_soc::rtl
