> 历史记录：以下结果属于 2026-11-15 的 CI 适配版本，不代表本轮架构调整后的验证状态。

# 流片考核适配验证

验证日期：2026-11-15。工作分支：`tapeout-ci`。身份：`ysyx_25080230 / 李博涵`。

## 实现范围

自有源码由主仓库管理，顶层仅 `rt-thread-am`、`ysyxSoC` 为子模块。
官方 `am-kernels` CI 分支、`nvboard` no-gui 分支作为固定版本下载依赖，
组件来源及补丁基线记录在 [SOURCES.json](SOURCES.json)。

`npc`、`ysyxsoc` 分别发布平台契约和构建产物。模型 ABI 保持 v14，
runner 继续负责执行、退休边界差分、SDB 和轨迹。
NEMU 的 FENCE.I 退休事件同步为到 PC+4 的 redirect，与 RTL 的取指刷新一致。

四值与网表仿真共用导出 CPU、纯 HDL AXI 测试平台和 bin 加载逻辑。
CPU 从 `0x30000000` 复位，Boot ROM 跳至 `0x80000000`，
AM 向 RAM 末字写入退出码；未初始化内存保持 X，错误状态不会被当作 PASS。

## 系统与指令验证

以下命令在工作区根目录运行，设置 `AM_HOME=$PWD/abstract-machine`。
表中 Verilator 系统测试均启用 NEMU 退休差分。

| 验证 | 实际命令或参数 | 结果 / 本地日志 |
| --- | --- | --- |
| 独立核 cpu-tests | `make -C am-kernels/tests/cpu-tests ARCH=riscv32e-npc DUT=npc REF=nemu run` | 35/35，`build/validation/cpu-tests-npc.log` |
| SoC cpu-tests，冷构建并行运行 | `make -j4 -C am-kernels/tests/cpu-tests ARCH=riscv32e-ysyxsoc DUT=soc REF=nemu run` | 35/35，`cpu-tests-soc-cold-final.log` |
| RISC-V tests | `make -j4 -C riscv-tests-am TEST_ISA=i ARCH=riscv32e-ysyxsoc DUT=soc REF=nemu run` | 38/38，`riscv-tests-soc-complete.log` |
| Architecture tests | `make -j4 -C riscv-arch-test-am TEST_ISA="E Zifencei" ARCH=riscv32e-ysyxsoc DUT=soc REF=nemu run` | 38/38，含大镜像 JAL 与 FENCE.I，`arch-tests-soc-complete.log` |
| MicroBench | `ARCH=riscv32e-npc DUT=npc REF=nemu` 与 `ARCH=riscv32e-ysyxsoc DUT=soc REF=nemu` | 两平台 PASS，`microbench-npc.log`、`microbench-soc.log` |
| RT-Thread | `python3 scripts/check-rtt.py --platform ysyxsoc --dut soc --ref nemu` | `help`、`am_hello`、`am_microbench`、`echo` 全部完成并回到提示符 |
| RT-Thread 独立核 / NEMU | `--platform npc --dut npc --ref nemu`；`--platform ysyxsoc --dut nemu` | 同一命令序列通过，`rtt-npc-harness-final.log`、`rtt-nemu-harness-final.log` |
| SPI master | `make -C tests/am/mytest ARCH=riscv32e-ysyxsoc ALL=spitest DUT=soc REF=nemu run` | FAST_FLASH 下寄存器/bitrev PASS，`spi-registers-fast.log` |

除第一个日志路径外，表内日志均相对于 `build/validation/`。
核对了测试逐项汇总，没有以外层 Make 的退出码替代 PASS 统计。
RT-Thread 验证输出完成后向本次 runner 发送 SIGINT，并保留外层 Make 完成自动追踪；
其 `INTERRUPTED`/130 来自主动结束等待输入的 shell。

SoC 默认复用官方 `FAST_FLASH` XIP 行为模型，保留真实 AXI/APB 与 SPI master 寄存器。
逐位 Flash 模式 `FAST_FLASH=0` 已通过 SoC cpu-tests 和 RT-Thread；
大 JAL 镜像使用默认快速模式完成，未在逐位模式下等待其长时间加载。

## RTL、四值、网表与调试

| 验证 | 结果 |
| --- | --- |
| `make -C npc check` | 通过，`check-rtl-final.log` |
| 两平台包装 `make -C npc PLATFORM=<平台> lint` | 通过；CI 固定工具包也通过，`pinned-lint-{npc,soc}.log` |
| `make -C npc formal-icache` | 复位后 20 拍 BMC 与 cover 均 PASS，`formal-icache-final.log`；这是有界检查 |
| `make -C npc verilog` | 导出单模块 `npc/build/ysyx_25080230.v`，纯 Verilog 回读检查通过 |
| Icarus RTL MicroBench | CI 固定工具包下 PASS，`pinned-iverilog-final.log` |
| Nangate45 映射后 MicroBench | CI 固定工具包下 PASS，`pinned-gate-final.log` |
| 映射后失败退出 | 退出码 7 被拒绝，`pinned-gate-negative.log` |
| Icarus 失败路径 | 非零退出码、空镜像、超时循环和测试注入的 AXI 控制 X 均被拒绝 |
| FST 波形 | dummy 正常结束且生成有效 FST，`iverilog-wave.log` |
| runner SDB | 单步、寄存器、存储器读取、观察点增删、继续执行通过，`sdb.log` |
| 退休轨迹 | INSTTRACE/MTRACE 产物非空，运行 PASS，`trace.log` |

表内日志均位于 `build/validation/`。I-cache 的两处局部 payload 类型改为显式 packed struct，
字段和位宽保持不变，使 CI 的旧版 Verilator 及 slang 均可解析；上述形式检查在修改后完成。

## 固定 CI 工具与干净重建

下载并实际使用[公开 CI](https://github.com/sashimi-yzh/ysyx-submit-test/blob/master/.github/workflows/autotest.yml)
固定的 OSS CAD Suite **2025-11-24**：
Yosys 0.59+117、Verilator 5.043、Icarus 13.0 devel。
工具存放在忽略的 `build/ci-tools/`，未改动项目依赖版本。
旧版 Verilator 使用共享 Make 规则从其对象列表生成 PIC 模型库与 runtime 库。

CI 的 Yosys `clockgate` 对复位优先的 SDFFE 未将同步复位合入门控使能，
会使部分控制寄存器在功能使能为零时错过复位；参考
[该版本转换实现](https://github.com/YosysHQ/yosys/blob/33a49452d/passes/techmap/clockgate.cc)。
导出适配器将这一类寄存器转换为显式数据复位和 `reset | enable`，源 RTL 不变。
`make -C npc check-export` 针对时钟、使能、复位的全部极性组合及混合位复位值，
比较原生 SDFFE 与实际导出映射，64/64 个等价点通过；该检查随 `verilog` 自动执行。
证明日志为 `build/validation/export-equivalence.log`，没有修改官方综合脚本或标准单元模型。

在 `build/ci/ysyx-workbench/` 从暂存源码导出独立检出目录，
以固定上游基线克隆两个子模块、解析 mailbox 并应用补丁、初始化 Rocket-Chip、
生成 Chisel RTL。没有复制原工作区的仿真动态库或对象。
fixture 的 Git tracer 按公开 CI 方式关闭；主工作区始终保留自动追踪。

固定工具包下，两个平台的 dummy + NEMU 差分及 Icarus RTL dummy 均 PASS，
见 `build/validation/pinned-ci.log`。重新生成 SoC 后，RT-Thread 的四条交互命令也全部完成，
见 `build/validation/pinned-rtt.log`；对应完整输出位于
`build/ci/ysyx-workbench/build/validation/rtt-ysyxsoc-soc-commands.log`。

Nangate45、500 MHz、`clock` 的综合及 STA 已通过：映射后面积 **26723.424**，
最差 setup slack **+0.312 ns**，网表中 DLH/DLL 单元数为零。
这是该工艺库和约束下的综合静态时序结果。
日志及报告位于 `build/validation/pinned-sta-final.log`、`build/validation/pinned-sta/`。
最终导出的 RTL 和这份映射后网表运行同一 MicroBench 镜像，十个项目均通过，
都输出 `MicroBench PASS`，并由 HDL 测试平台确认退出码为零。
最终检出目录重新执行初始化、等价检查和 Verilog 导出也通过，
生成文件与主工作区一致，见 `build/validation/clean-final-package.log`。

原工作区已有的 Rocket-Chip SRAM 选择寄存器修复已保存为
`ysyxSoC/patch/rocket-chip-sram.patch`，由 `dev-init` 幂等应用，
避免新克隆时丢失响应背压期间的地址选择状态。
两套子模块的最终补丁总量约 186 KiB，小于公开 CI 的 1 MiB 限制。

## 交付状态与边界

未创建手工提交或推送，`main` 保持原提交。测试产生的 `tracer-ysyx` 自动提交已保留。
公开测试在本地按 CI 入口复现；没有触发远程考核流程，也没有访问私有 `more-tests`。
所有构建、工具包、波形与原始测试日志均位于忽略目录，不进入提交材料。
