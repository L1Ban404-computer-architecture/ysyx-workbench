# RISC-V 仿真工作区

当前分支 `tapeout-ci` 正在收敛组件边界。内部使用 `ISA=riscv32e|riscv32`、
`PLATFORM=core|soc`，默认 `riscv32e/core`。本轮优先整理架构，后续再接 CI。

## 组件边界

| 组件 | 职责与依赖 |
| --- | --- |
| `platform` | 唯一的平台配置源，维护内存、MMIO、权限、复位 PC、镜像加载信息；提供 Kconfig/fixdep 和 C/Make 生成工具 |
| `abstract-machine` | 消费 platform，编译用户程序及 AM/klib，产生 ELF/bin；普通构建不运行仿真 |
| `abstract-machine/run.mk` | 总编排入口，构建应用、所选模型、runner，并传入动态库路径运行 |
| `riscv-runner` | 独立生成仿真引擎，发布 ABI；不配置平台、不构建其他组件、不提供 Make run 入口 |
| `nemu` | 消费 platform，按所选 ISA 和当前平台配置生成一个软件模型动态库 |
| `npc/riscv-core` | 处理器 RTL、综合、Verilog 导出、独立验证、离线分析工具 |
| `npc/corelib` | 独立核动态库，固定 RAM/UART 布局；只消费核心 RTL 和 runner API |
| `npc/soclib` | 完整 ysyxSoC 动态库，固定实际硬件布局；消费核心 RTL、ysyxSoC、NVBoard 和 runner API |

仅 `rt-thread-am`、`ysyxSoC` 为顶层子模块，SoC 的嵌套依赖沿用上游结构。
`am-kernels`、`nvboard` 为官方下载依赖，不纳入提交。来源见 [SOURCES.json](SOURCES.json)。

## 配置与构建

```sh
export YSYX_HOME="$PWD"
export AM_HOME="$PWD/abstract-machine"
./init.sh

# core/soc 各自保存配置，普通构建保留已有配置
make -C platform menuconfig PLATFORM=core
make -C platform menuconfig PLATFORM=soc

# 只构建用户程序
make -C am-kernels/kernels/hello ISA=riscv32e PLATFORM=core image
make -C am-kernels/kernels/hello ISA=riscv32e PLATFORM=soc image
```

平台配置保存在 `platform/configs/<平台>/.config`；默认值在对应 `_defconfig` 中。
`core_defconfig`、`soc_defconfig` 会显式重置对应配置。
AM 和 NEMU 通过 platform 的消费入口，在自己的 `build/` 内生成 `platform.h`、
`platform.mk`。配置不包含 ISA、编译器优化或调试选项。

core 默认是从 `0x80000000` 直接执行的 128 MiB RAM，只提供 UART，不带 bootloader，
定时器及其他 AM 设备报告不可用。soc 默认从 `0x30000000` Flash 启动，
经 SRAM 搬运至 SDRAM，保留目前 ysyxSoC 的设备支持。
两平台的 AM 实现在同一个 `am/src/platform` 目录中，通过配置宏选择能力。

RTL 模型的地址及设备配置固定在各自源码中，构建不读取 platform。
修改 platform 不会修改硬件，运行 RTL 时应与对应硬件布局一致。

讲义的两个 ARCH 值仅由 `abstract-machine/scripts/ci-arch.mk` 映射：
`riscv32e-npc` → `ISA=riscv32e PLATFORM=core`，
`riscv32e-ysyxsoc` → `ISA=riscv32e PLATFORM=soc`。
其余 AM 构建实现不以 ARCH 选择平台。native 源码保留，本轮未提供 native 构建入口。

## 运行与模型

```sh
make -f abstract-machine/run.mk APP=am-kernels/kernels/hello \
  ISA=riscv32e PLATFORM=core DUT=npc REF=nemu run
make -f abstract-machine/run.mk APP=am-kernels/kernels/hello \
  ISA=riscv32e PLATFORM=soc DUT=nemu run
```

DUT 可选 `nemu/npc/ysyxsoc`；`npc` 对应 core，`ysyxsoc` 对应 soc。
REF 留空关闭差分，本轮实际支持 `REF=nemu`。RTL 库声明只支持 DUT，
作为 REF 时引擎会在实例化前拒绝。默认 DUT 随平台选择，默认 REF 为空。
`SDB=1`、`INSTTRACE=1`、`MTRACE=1` 由总入口转交引擎，`WAVE=1` 控制 RTL 库的波形构建。

模型产物为 `nemu/build/<ISA>-<PLATFORM>/nemu.so`、
`npc/corelib/build/<ISA>/npc.so`、`npc/soclib/build/<ISA>/ysyxsoc.so`。
runner 只生成一份 `riscv-runner/build/sim-runner`，支持直接传入路径：

```sh
make -C riscv-runner
riscv-runner/build/sim-runner --dut /absolute/model.so --image /absolute/program.bin
```

ABI v15 通过 `rv_sim_query_model` 获取 ISA、平台布局标识和角色能力。
同一引擎在运行时适应 RV32E/RV32I，并按退休边界做差分。

## 独立验证与交付

```sh
make -C npc/riscv-core check
make -C npc/corelib lint ISA=riscv32e
make -C npc/soclib lint ISA=riscv32e
make -C npc/riscv-core sim-iverilog IMG=/absolute/core-program.bin
# 形式化与离线分析入口保留，按需单独运行
make -C npc/riscv-core formal-icache
```

四值测试直接从 RAM 启动，未初始化内存保留 X，通过退休的 `ebreak/a0` 判断结束。
AM 不写仿真专用退出邮箱。离线工具要求显式提供轨迹，不隐式构建应用或 NEMU。

本轮实际验证见 [VALIDATION.md](VALIDATION.md)，上轮 CI 结果单独归档，不能作为当前通过证据。
未保证现有 CI、网表入口或 RT-Thread 全流程通过。
修改子模块后使用 `python3 scripts/export-patches.py` 更新补丁；不会手动创建提交。
Make 自动生成的 tracer 提交保留，运行追踪由总入口负责。
