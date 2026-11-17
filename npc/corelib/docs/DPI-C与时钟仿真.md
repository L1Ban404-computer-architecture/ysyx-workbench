# DPI-C 与时钟仿真

mini-soc 使用 Verilator 参数 `--top-module riscv_core_sim --prefix Vtop` 生成固定名称
的 C++ 模型。核心的 imem 和 dmem CoreBus 分别连接顶层 `mem_sim`；请求握手后由
DPI-C 函数同步访问 C++ 地址空间，响应由 RTL 队列在默认一周期后返回。

- imem 固定发出 executable word read；
- dmem 显式传递地址、读写方向、CoreBus size、写数据和 byte strobe；
- C++ 地址空间继续统一检查宽度、自然对齐、边界、权限和设备拒绝状态；
- 成功读取返回保持 CoreBus byte lane 布局的数据，失败返回零数据和 error；
- RTL 将 error 转换为精确的 instruction/load/store access-fault；
- 默认 imem/dmem 均为一周期响应、单 outstanding，MMIO 副作用只在请求握手时执行一次。

DPI import 是共享库内的 C 符号，本身不携带模型实例。Harness 在每次 `Vtop::eval()`
期间建立可嵌套的线程局部地址空间绑定，求值返回后立即恢复旧绑定。这样不同 runner
句柄可以在不同线程并行执行，未绑定的意外 DPI 调用则确定性返回 error。

`Harness::tick` 依次求值低电平、上升沿和回落低电平，每阶段推进一个仿真时间单位。
`Harness::reset` 将低有效 `rst_ni` 保持五个完整周期，并持续驱动
`boot_pc_i=CONFIG_RESET_VECTOR`。退休 trace 和性能计数器是 `riscv_core_sim` 的公开
输出端口，不再依赖 Verilator 私有层次名。
