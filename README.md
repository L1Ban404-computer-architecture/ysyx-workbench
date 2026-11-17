# 一生一芯流片考核工作区

考核身份：`ysyx_25080230`，李博涵。`tapeout-ci` 将自有源码集中在主仓库，
仅 `rt-thread-am` 和 `ysyxSoC` 使用子模块。原组件提交、官方依赖版本及补丁基线见
[SOURCES.json](SOURCES.json)。主线开发分支保持原有组织方式。

## 初始化

需要 GNU Make、C/C++ 编译器、Python 3、Flex/Bison、Verilator、带 slang 前端的
Yosys、Icarus Verilog、Mill/JDK、SCons、SDL2 及其 image/ttf 开发包。
裸机默认使用 CI 的 `riscv64-linux-gnu-` 工具链，可通过 `CROSS_COMPILE` 覆盖。
AM 提供 freestanding ILP32 的兼容头，无需改写系统 glibc 头文件。

```sh
export YSYX_HOME="$PWD"
export AM_HOME="$PWD/abstract-machine"
./init.sh
```

初始化脚本下载固定版本依赖、应用考核补丁并初始化 SoC，不修改 shell 配置、不提交代码。
`am-kernels`、`nvboard` 不进入提交树；考核 CI 会在这些位置重新拉取官方源码。
自有 AM 工作负载位于 `tests/am/`。SoC 的上游依赖仍由其官方 `dev-init` 管理。

## 平台与运行

| AM 架构 | 程序入口与内存 | 默认模型 |
| --- | --- | --- |
| `riscv32e-npc` | `0x80000000`，128 MiB 平坦 RAM | 独立核 Verilator |
| `riscv32e-ysyxsoc` | `0x30000000`，Flash → SRAM → SDRAM | 完整 SoC + NVBoard |

runner 发布每个平台的契约到 `riscv-runner/api/generated/<平台>/`。
构建入口自动调用该发布流程；模型、runner 和 AM 消费同一契约。
中间文件按平台隔离，切换架构不会覆盖另一套产物。

```sh
make -C am-kernels/tests/cpu-tests ARCH=riscv32e-npc ALL=dummy DUT=npc REF=nemu run
make -C am-kernels/tests/cpu-tests ARCH=riscv32e-ysyxsoc ALL=dummy DUT=soc REF=nemu run
make -C am-kernels/kernels/hello ARCH=riscv32e-ysyxsoc DUT=nemu run mainargs=hello
```

`DUT=nemu` 使用同一个 runner 驱动 NEMU，`REF=nemu` 启用退休边界差分。
默认关闭差分和波形。`SDB=1`、`INSTTRACE=1`、`MTRACE=1`、`WAVE=1`
可用于本地调试，参数说明见 `make -C riscv-runner help`。
SoC 默认使用 SDL dummy 驱动运行官方 no-gui NVBoard，串口输入输出经过真实 UART 引脚。
默认启用官方 `FAST_FLASH` XIP 行为模型；`FAST_FLASH=0` 可恢复逐位 SPI Flash 传输。
两种模式都保留 AXI/APB 通路与 SPI master 寄存器，镜像格式相同。
NEMU 和独立核的 UART 从标准输入非阻塞接收字符。

## CI 入口

```sh
make -C nemu
make -C npc verilog
make -C ysyxSoC dev-init
make -C ysyxSoC verilog
make -C npc sim-iverilog IMG=/absolute/path/program.bin
make -C npc sim-iverilog-netlist IMG=/absolute/path/program.bin NETLIST=/absolute/path/netlist.v CELLS=/absolute/path/cells.v
```

`verilog` 自动执行复位/使能导出映射的等价检查，再导出单模块 `npc/build/ysyx_25080230.v`，复位入口固定为 `0x30000000`。
四值和网表仿真共用纯 HDL AXI 测试平台，由 Boot ROM 跳转至 `0x80000000`，
用 `$fread` 直接载入 bin。未初始化 RAM 保留 X。
独立核 AM 在 RAM 末尾 `0x87fffffc` 写入退出码，再执行 `ebreak`；测试平台据此判断结果，
不依赖内部层次名或异常栈布局。该状态字不占用堆栈。
`IMG` 路径相对于 `npc/`，`MAX_CYCLES` 可指定周期上限，`WAVE` 可指定调试波形路径。

`abstract-machine/scripts/platform/npc.mk` 和 `tools/insert-arg.py` 接受 CI 的
mainargs 替换流程。SoC 构建只依赖 `ysyxSoC/build/` 中的缓存 RTL，不依赖 Mill 的 `out/`。

## RT-Thread 与回归

```sh
make -C rt-thread-am/bsp/abstract-machine ARCH=riscv32e-ysyxsoc init
make -C rt-thread-am/bsp/abstract-machine ARCH=riscv32e-ysyxsoc DUT=soc REF=nemu run
python3 scripts/check-rtt.py --platform ysyxsoc --dut soc --ref nemu
python3 scripts/check-rtt.py --platform npc --dut npc --ref nemu
make -C npc check
make -C npc PLATFORM=npc lint
make -C npc PLATFORM=ysyxsoc lint
```

交互检查脚本实际执行 `help`、`am_hello`、`am_microbench`、`echo`，
核对输出与 shell 提示符后仅向本次 runner 发送 SIGINT，保留外层 Make 完成追踪。
RT-Thread 不会自行结束；主动中断后的 `INTERRUPTED`/130 需结合此前完整输出判定。
测试日志存放在 `build/validation/`，各模型及 AM 的产物位于对应 `build/`。
实际命令、结果与验证范围见 [VALIDATION.md](VALIDATION.md)。

## 补丁与提交

```sh
python3 scripts/export-patches.py
```

脚本从两份子模块工作树与固定上游基线的差异生成可被 `git am` 读取的 mailbox，
包括尚未提交的新文件，并检查补丁总量小于 1 MiB；不会创建提交或修改真实索引。
CI 从上游重新克隆并应用 `patch/rt-thread-am/`、`patch/ysyxSoC/` 的补丁。
子模块改动后应重新导出补丁，确保源码和提交材料一致。

真实编译及运行会自动更新 `tracer-ysyx`，记录 `compile NEMU`、`run NEMU` 或 `sim RTL`。
考核提交需要发布工作分支和追踪分支。手动提交与推送仍需用户明确授权。
