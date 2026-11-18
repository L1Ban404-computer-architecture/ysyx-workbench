#pragma once

#include <riscv_sim_api.h>

#include "isa/riscv32/state.hpp"
#include "memory/address_space.hpp"

namespace nemu::riscv32 {

/// RV32/RV32E 单步执行器。
///
/// Executor 本身无状态且不拥有 Cpu/AddressSpace。execute 完成取指、译码、执行、
/// trap 提交和退休记录生成；热路径不分配内存、不使用虚调用。
class Executor {
 public:
  /// 执行一条指令。空 trace 返回 EINVAL；模型生命周期由上层 Model 管理。
  int execute(Cpu &cpu, memory::AddressSpace &space,
              rv_sim_retire_trace_t *trace) noexcept;
};

}  // namespace nemu::riscv32
