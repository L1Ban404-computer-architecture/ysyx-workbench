#pragma once

#include <array>

#include <riscv_sim_api.h>

#include "core/platform_config.hpp"
#include "core/types.hpp"

namespace nemu::riscv32 {

/// 一个 RV32/RV32E hart 的完整架构可见状态。
///
/// GPR 数量由生成契约决定；CSR 仅保存当前模型实际支持的机器态寄存器。所有成员
/// 都属于单个 Model，不存在全局当前 CPU。
struct Cpu {
  std::array<Word, CONFIG_GPR_COUNT> gpr{};
  Address pc = 0;
  Word mstatus = 0;
  Address mtvec = 0;
  Address mepc = 0;
  Word mcause = 0;
  Word mtval = 0;
};

/// 当前指令产生的同步异常，提交退休记录时统一进入 trap。
struct Exception {
  bool valid = false;
  Word cause = 0;
  Word tval = 0;
  Address epc = 0;
};

/// 单条指令的临时译码上下文。
///
/// snpc 是顺序下一 PC，dnpc 是最终下一 PC；二者不同即形成 trace 重定向。
/// 临时状态按值创建，执行结束后只有 Cpu 和公开退休 trace 被保留。
struct Decode {
  Address pc = 0;
  Address snpc = 0;
  Address dnpc = 0;
  Word instruction = 0;
  Exception exception;
  rv_sim_retire_trace_t trace{};
};

}  // namespace nemu::riscv32
