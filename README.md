# RV32 验证工作区

该仓库现在只承担工作区编排和课程兼容子模块；旧的
`physical-machine` 已移除，不再承载 RTL/NEMU 差分验证实现。

初始化已有子模块：

```bash
./init.sh
```

## 架构级差分验证

| 仓库 | 职责 |
| --- | --- |
| [riscv-core](https://github.com/L1Ban404-computer-architecture/riscv-core) | 独立、可综合的 RV32 RTL 核心 |
| [mini-soc](https://github.com/L1Ban404-computer-architecture/mini-soc) | RTL wrapper、确定性 RAM/设备与 `librv_soc.so` |
| [riscv-nemu](https://github.com/L1Ban404-computer-architecture/riscv-nemu) | 基于 NJU NEMU 的独立 RV32 参考模型 |
| [riscv-runner](https://github.com/L1Ban404-computer-architecture/riscv-runner) | 动态模型加载、退休事件比较、失败重放，以及 `api/` 中的版本化 ABI 与平台配置 |

模型以退休/陷阱事件为比较边界，不以 RTL 与解释器的周期对齐为边界。`mini-soc` 与
`riscv-runner` 在外部加载 `mini-soc` 与 `riscv-nemu` 的动态库；两个模型都不追踪
runner，也不包含任何处理器核心。用户通过 `mini-soc` 的 filelist 接入所选 RTL。

`riscv-core`、`mini-soc`、`riscv-nemu`、`riscv-runner`、`am-kernels`、
`abstract-machine`、`abstract-machine-back`、`nvboard` 和 `ysyxSoC` 均为本工作区的子模块。
