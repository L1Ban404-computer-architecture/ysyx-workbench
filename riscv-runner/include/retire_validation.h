#pragma once

#include <string>

#include "riscv_sim_api.h"

/** @brief 校验模型成功调用返回的 RV32 退休事务是否满足 ABI 约束。 */
bool ValidateRetireTrace(const rv_sim_retire_trace_t &trace,
                         std::string *error, uint32_t gpr_count);
