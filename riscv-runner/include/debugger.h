#pragma once

#include <cstdint>

class DebugAccess;
class Executor;

// 进入 SDB 交互循环，使用 DUT 的只读接口查询状态并通过执行器单步。
// gpr_count 是 DUT 的通用寄存器个数，用于限定寄存器枚举范围。
// 执行结束时返回。观察点触发时回到提示符。
void RunDebugger(DebugAccess &dut, uint32_t gpr_count, Executor &executor);
