# NEMU runner 模型

`nemu` 是面向相邻 `riscv-runner` 的 RV32 解释执行模型。它实现
`riscv_sim_api.h` 的动态库 ABI，并直接消费 runner 发布的 `npc` / `ysyxsoc` 平台契约；
本仓库不维护第二份地址表，也不会生成或修改 runner 配置。

```text
riscv-runner ── dlopen ──► build/<平台>/nemu.so
                               │
                 runner API / retire trace
                               │
                 RV32 ISA / platform address space
```

## 构建

`make` 自动同步所选平台的 runner 契约，并构建共享库。默认平台为 `ysyxsoc`。
官方 Kconfig / fixdep 工具位于 `tools/`，根 `.config` 控制宿主优化和调试选项；
ISA 和地址图由 runner 契约维护。

```sh
make
make PLATFORM=npc
make menuconfig
```

`make clean` 清理当前平台产物。契约启用 VGA 或 PS/2 时需要 SDL2 开发包。

## 支持边界

- 支持 RV32I 和 RV32E；RV32E 中引用 x16–x31 的编码产生非法指令异常。
- `ecall`、`ebreak` 及其他同步异常均按机器态 trap 进入 `mtvec`，并在退休 trace
  中上报 redirect 和提交后 CSR；model 不解释 PASS/FAIL。
- 明确拒绝 RV64/RV64E，因为当前 runner 退休 trace 的架构字段为 32 位。
- 按平台实现平坦 RAM 或 SRAM、MROM、Flash、PSRAM、SDRAM 多窗口及其 RWX 权限。
- UART16550 提供裸机程序所需的寄存器和日志输出；SPI、GPIO 提供确定性最小模型；
  VGA 在 DUT 功能模式下通过 SDL2 显示 640×480 帧缓冲，PS/2 将宿主键盘转换为
  Set-2 扫描码供裸机软件读取。
- core-local CLINT 提供只读 64 位 `mtime`，每退休一条 DUT 指令递增一次；当前不实现
  `mtimecmp`、`msip` 或外部中断，因此模型不合成异步中断。
- 同一进程只允许一个活动模型实例；销毁后可以重新配置和创建。

地址空间、设备细节和 ABI 生命周期见 [平台模型](docs/平台模型.md)。
项目与原始 NEMU 的关系见 [上游基线](docs/上游基线.md)。

考核平台固定为 RV32E。
模型验证使用 runner 加载 AM 镜像进行端到端差分，流程见工作台根目录 README。
FENCE.I 忽略保留字段，并上报到下一条指令的退休 redirect，与 RTL 的取指刷新语义一致。
mstatus 的可写位与 RTL 保持一致：MIE/MPIE 可写，MPP 固定 M-mode，其余位读零。
