#pragma once

#include <cstddef>

#include "core/types.hpp"

namespace nemu::riscv32 {

/// 一条 32 位指令规则的预计算匹配键和掩码。
struct InstructionPattern {
  Word key;
  Word mask;
};

template <std::size_t N>
consteval InstructionPattern makeInstructionPattern(const char (&text)[N]) {
  // 空格仅用于按 RISC-V 字段排版；0/1 是固定比特，? 是通配比特。
  // consteval 保证解析完全发生在编译期，执行热路径只保留一次 and/compare。
  Word key = 0;
  Word mask = 0;
  unsigned count = 0;
  for (std::size_t i = 0; i + 1 < N; ++i) {
    const char c = text[i];
    if (c != '0' && c != '1' && c != '?') continue;
    key = (key << 1) | (c == '1' ? 1u : 0u);
    mask = (mask << 1) | (c == '?' ? 0u : 1u);
    ++count;
  }
  // 项目规则必须恰好提供 32 个有效字符。{0, 0} 是显式的错误退化值，
  // 它会匹配任意指令，因此新增规则不得依赖该退化值。
  return count == 32 ? InstructionPattern{key, mask}
                     : InstructionPattern{0, 0};
}

constexpr bool matches(Word instruction,
                       InstructionPattern pattern) noexcept {
  // 通配位在 mask 中为 0，不参与比较。
  return (instruction & pattern.mask) == pattern.key;
}

}  // namespace nemu::riscv32
