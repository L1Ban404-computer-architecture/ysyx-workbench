# Runner 接口与差分测试

mini-soc 实现 `riscv_sim_api.h` ABI v14 的九个入口。`rv_sim_create` 直接接收 role 与
`output_path_prefix`；旧 `rv_sim_configure` 不再导出。`rv_sim_query_platform` 返回
ABI 版本和编译进动态库的 `CONFIG_PLATFORM_ID`。

mini-soc 只承担 DUT 角色；`rv_sim_create` 对 `RV_SIM_ROLE_REF` 返回 `ENOTSUP`。

每次 `rv_sim_execute_instruction` 推进时钟直到一条指令退休，并返回 PC、指令、GPR
写回、访存、redirect 和提交后 CSR 快照。MMIO 成功访问设置
`skip_difftest`，runner 随后让 NEMU 应用 DUT 已提交行为，不会再次读取设备或重复
UART 输出。RTL 的 redirect 只在下一 PC 确实偏离 `pc+4` 时置位，包装层直接保留
该退休语义。访问错误和其他同步异常只通过 redirect 与退休后 CSR 描述，不由
model 分类或终止；runner 也不根据 CSR 判断异常是否属于当前指令。

包装层通过退休写回维护 x0..x31，并根据 redirect 维护下一 PC；这些影子值只服务于
SDB，不影响 RTL 执行。EBREAK 和异常均按普通架构 trace 参与 DiffTest，PASS/FAIL
由 runner 根据自己维护的 a0 判断。

宿主窗口关闭时，当前退休 trace 仍正常返回；下一次 execute 返回 `ECANCELED`。

mini-soc 无法把 PC/GPR/CSR 写回 RTL，因此 `rv_sim_execute_behavior` 返回 `ENOSYS`；
它只能用作 DUT。`rv_sim_read_memory` 只读取普通存储，避免调试操作触发设备副作用。

退休 trace 的 `instid` 由 RTL WB 提交沿产生，可直接与波形中的
`debug_retire_instid` 对照；runner 将它视为不透明标识，不校验连续性。
cycle、instret 及后续扩展的性能计数器属于 RTL model 私有状态，不通过
runner ABI 上报。成功开始过执行的实例在 `rv_sim_destroy` 前只向终端输出一行
IPC；IPC 与完整的分组计数器同时写入 `<output_path_prefix>-perf.log`。
日志首行的 `redirect` 为最终送到 IF 的改道事件总数，包含 EX 分支/跳转和
WB 异常、MRET、FENCE.I 重取指；EX 与 WB 同拍改道经仲裁只计一次。
未实际产生 redirect 的分支/跳转不计入，例如目标为顺序 PC+4 的跳转。
