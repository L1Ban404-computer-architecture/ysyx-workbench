#pragma once

class DebugAccess;
class Executor;

// 进入 SDB 交互循环，使用 DUT 的只读接口查询状态并通过执行器单步。
// 执行结束时返回。观察点触发时回到提示符。
void RunDebugger(DebugAccess &dut, Executor &executor);
