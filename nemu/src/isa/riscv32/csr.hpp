#pragma once

#include <cstdint>

#include "isa/riscv32/state.hpp"

namespace nemu::riscv32 {

/// 将 CPU 恢复为契约定义的 reset vector 和机器态初值。
void resetCpu(Cpu &cpu) noexcept;
/// 读取已实现 CSR；value 必须非空，未知编号返回 false。
bool readCsr(const Cpu &cpu, std::uint32_t csr, Word *value) noexcept;
/// 写入已实现 CSR并施加 WARL 约束；未知编号返回 false。
bool writeCsr(Cpu &cpu, std::uint32_t csr, Word value) noexcept;
/// 以机器态同步异常进入 trap，更新 mepc/mcause/mstatus 并返回 mtvec。
Address raiseTrap(Cpu &cpu, Word cause, Address epc) noexcept;
/// 执行 mret 的 mstatus 状态恢复并返回 mepc。
Address returnFromTrap(Cpu &cpu) noexcept;

}  // namespace nemu::riscv32
