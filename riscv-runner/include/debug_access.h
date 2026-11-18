#pragma once

#include <cstddef>
#include <cstdint>

#include "riscv_sim_api.h"

/** @brief 调试命令和轨迹采集使用的只读模型接口。 */
class DebugAccess {
 public:
  virtual ~DebugAccess() = default;

  virtual int ReadRegister(rv_sim_reg_kind_t kind, uint32_t index,
                           uint64_t *out) = 0;
  virtual int ReadMemory(uint64_t addr, void *buf, size_t size) = 0;
};
