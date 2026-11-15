#pragma once

#include <cstdint>

namespace nemu {

/// RV32 架构字长。内部统一使用无符号值保存位模式，符号运算在指令语义处显式转换。
using Word = std::uint32_t;
/// RV32 物理地址。外部 ABI 虽可传入 64 位地址，进入总线前必须完成范围校验。
using Address = std::uint32_t;

}  // namespace nemu
