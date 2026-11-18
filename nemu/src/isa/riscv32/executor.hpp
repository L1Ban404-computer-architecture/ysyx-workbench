#pragma once

#include <riscv_sim_api.h>

#include "isa/riscv32/state.hpp"
#include "memory/address_space.hpp"

namespace nemu::riscv32 {

// 执行一条 RV32I/RV32E 指令，更新 CPU 并生成退休记录。空 trace 返回 EINVAL。
int executeInstruction(Cpu &cpu, memory::AddressSpace &space,
                       rv_sim_retire_trace_t *trace) noexcept;

}  // namespace nemu::riscv32
