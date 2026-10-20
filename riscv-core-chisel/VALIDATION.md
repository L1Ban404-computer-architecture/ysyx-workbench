# 验证记录

以下为 2026-10-20 在当前工作区、当前 runner 平台契约下的实际验证结果。
联合测试使用 RV32E（`CONFIG_RVE=y`、`RVE=1`）、NEMU 参考模型，并通过原有
AM/runner Makefile 运行。测试触发的根 Makefile 自动追踪流程正常完成；没有
手动提交。本实现生成的 RTL、DUT 动态库和验证日志均保留在本目录 `build/` 下。

## 完整 SoC

```sh
make -C riscv-core-chisel smoke DUT=soc
make -C riscv-core-chisel rt-thread-check DUT=soc TIMEOUT=300
```

两项验证均使用本目录生成的 CPU 和隔离的
`build/models/rve1/soc/soc.so`，复用现有完整 SoC 的 AXI、SPI Flash、SDRAM、
UART 与 NVBoard 路径。既有 `ysyx-soc/ysyxSoC/build/ysyxSoCFull.v` 已存在，
本次没有修改或重新生成外设 SoC。RT-Thread 测试开始前已重新生成 RTL、
重建模型，包含最终的兼容接口包装。

| 项目 | 实际结果 | 主要证据 |
| --- | --- | --- |
| cpu-tests `dummy` | PASS | runner 报告 `program ended with a0=0`；测试汇总 `[dummy] PASS`；NEMU 差分启用且无错误。 |
| RT-Thread 启动及当前脚本 | PASS，检查后主动结束 | RT-Thread 5.0.1 启动信息、`Hello RISC-V!`、当前 `help` 脚本完整 11 项命令列表，以及返回的 `msh >` 均已出现。 |

RT-Thread 返回 shell 提示符后，检查脚本只向本次 `sim-runner` 发送 `SIGINT`，
并等待外层 make 完成自动追踪。最后观测的 `instid` 为 652569，差分仍启用，
没有差分错误。runner 的 `INTERRUPTED`、130，以及自动追踪中的 `FAIL` 标签
来自这次主动结束；功能通过证据是完整启动和脚本输出及返回的 shell 提示符。
`rt-thread-check` 最终返回零并报告 `PASS (stopped after shell prompt)`。

可复查的日志：

- `build/log/rve1/soc/smoke.log`
- `build/log/rve1/soc/rt-thread.log`
- `build/log/rve1/soc/runner/runner.log`
- `build/log/rve1/soc/runner/dut-soc-perf.log`

上述两项共用详细 runner 日志目录，那里保留最后一次 RT-Thread 测试的内容；
两项各自的控制台日志分别完整保存。

## I-cache 有界形式化

本次实际执行了 `formal-icache` 目标对应的配置生成和求解命令：

```sh
cd riscv-core-chisel
python3 scripts/integration.py formal build/generated/rve1/rtl \
  ../riscv-core/formal/icache build/formal/rve1/icache.sby
sby -f --prefix build/formal/rve1/icache build/formal/rve1/icache.sby
```

结果为 `DONE (PASS, rc=0)`。Yosys/slang 前端报告 0 错误、0 警告，Bitwuzla
完成 20 拍 BMC，总耗时 106 秒。验证使用单独生成的 `ChiselICacheFormal`，
几何为 8 字节行、4 组、2 路、轮转替换，并保留缓存内部的 SVA 断言。原工程
只提供协议类型声明和 `fv_*.sv` 验证环境，未把原缓存逻辑作为 DUT。

该检查覆盖测试环境中的请求背压、AXI 等待、WRAP 回填、flush 和 invalidate
交互下的取指归属与数据一致性；20 拍有界通过不代表无界证明或所有缓存几何
均已验证。产物及求解日志位于 `build/formal/rve1/icache/`。

## mini-soc 联合测试

```sh
make -C riscv-core-chisel smoke
make -C riscv-core-chisel cpu-tests
make -C riscv-core-chisel rt-thread-check
```

`smoke` 的 runner 和 dummy 汇总均为 PASS。随后完整 `cpu-tests` 的 36 项测试
全部 PASS（包括 load-store、unalign、排序、字符串、递归和整数运算），逐条
NEMU 差分启用。全量测试及 RT-Thread 都完成了正常 Make 自动追踪。
初次冒烟的追踪因执行沙箱禁止 Git 写入而失败，后续联合测试使用允许正常
追踪的执行权限，没有绕过追踪或手动补提交。

RT-Thread 输出启动信息、`Hello RISC-V!`、完整 11 项 `help` 列表并返回
`msh >`，未出现差分错误。脚本随后只中断本次 runner，外层 make 完成追踪；
最后观测 `instid=645676`，检查最终报告 PASS。这里的 `INTERRUPTED`/130
对应按要求主动结束；通过证据是程序完整输出和返回提示符。

日志分别保存在 `build/log/rve1/npc/smoke.log`、`cpu-tests.log` 和
`rt-thread.log`，完整命令日志还保存在 `build/cpu-tests-command.log` 与
`build/rt-thread-npc-command.log`。详细 runner 日志目录复用，保留最后一次运行。

## 构建、AXI 与分支预测

```sh
make -C riscv-core check RVE=1
make -C riscv-core-chisel check RVE=1
make -C riscv-core-chisel check RVE=0
make -C riscv-core-chisel lint-npc
make -C riscv-core-chisel lint-soc
make -C riscv-core-chisel test-components
```

以上检查均通过。原核心检查遵循工作区要求；新核心两种 ISA 均通过相同
Yosys/slang 综合语义前端，两个实际仿真包装均通过 Verilator lint。

AXI 适配测试完成 6000 笔事务，覆盖 1523 次 AW/W 独立接收、2650 次零周期
响应、2026 次错误/坏 ID/坏 RLAST，以及 3075 次响应背压。
BTB 测试完成 50000 拍，覆盖 11408 次命中、21812 次分配和 681 次失效，
独立核对全 PC 标签、BTFN/JAL 预测、JALR 不训练与轮转替换。
日志在 `build/components-command.log`，构建产物在 `build/tests/components/rve1/`。

系统联合测试沿用当前 RV32E 平台契约；没有切换契约或另跑 RV32I 的 AM/SoC
联合镜像。RV32I 的覆盖来自独立单元、ABI、定向流水测试及生成/综合检查。
本次未做频率/面积对比、无界形式证明、板级实测或所有可配置几何的穷举验证。

## 指令单元、流水与公开接口

最终使用严格告警设置执行：

```sh
make -C riscv-core-chisel test-abi test-units test-core RVE=0
make -C riscv-core-chisel test-abi test-units test-core RVE=1
```

测试没有启用 `-Wno-fatal` 或屏蔽位宽告警，以下检查均无告警通过。

| 检查 | RV32I | RV32E |
| --- | --- | --- |
| 译码、立即数、ALU、分支及 CSR 与原 RTL 等价 | PASS，1,951,300 次逐字段检查 | PASS，1,951,300 次逐字段检查 |
| 三组总线延迟及请求背压下的定向流水测试 | PASS，每组 152 条退休，分别 348、533、1119 周期 | PASS，每组 158 条退休，分别 365、552、1162 周期 |

指令单元测试穷举全部 opcode/funct3/funct7 组合、全部 CSR 地址及关键寄存器
边界，并混合 10 万拍 CSR 写入、trap 和 MRET。流水测试逐条核对退休 PC、
指令、GPR 和五个 CSR，覆盖最近生产者优先、load/use、CSR 到 CSR/GPR 的
依赖、byte/half 符号扩展、分支循环、JAL/JALR、FENCE.I 自修改代码和同步异常。
异常处理程序将 mepc 前进 8 字节，跳过紧邻故障指令的年轻 store；测试确认
这些 store 没有发起数据请求，并检查 FENCE.I 在更老数据事务排空后才执行。

两种 ISA 的直接接口检查也全部通过：双 CoreBus 消费者在调试和 `SYNTHESIS`
模式下均通过 lint；公开模块端口与原核心相同，CoreBus 默认及 16 位地址、
64 位数据参数下的请求/响应结构、全部分离 modport、相关枚举编码，以及
bus/retire/performance 调试结构的位宽和打包布局与原声明一致。这项检查只
验证协议类型允许参数化，CPU 数据与地址宽度仍固定为 32 位。

最终 RV32I 集合日志为 `build/local-rve0-final.log`；RV32E 全集合日志为
`build/units-core-abi-rve1.log`。ABI 的原/新
布局、构建和两种 lint 详细日志保存在 `build/abi/rve*/`，独立单元及流水
测试产物分别位于 `build/units/rve*/` 和 `build/core-tests/rve*/`。


## 缓存参数和替换矩阵

```sh
make -C riscv-core-chisel test-cache
```

该命令对应本次执行的 `python3 tests/cache.py build/cache-tests`，以下四组
均通过严格 Verilator/Chisel 检查，无编译或展开告警。

| 行字节数 / 组数 / 路数 | 策略 | 1200 次替换模型请求的 hit / miss |
| --- | --- | --- |
| 16 / 4 / 2 | 轮转（SoC 默认） | 467 / 733 |
| 8 / 4 / 2 | 轮转 | 485 / 715 |
| 4 / 1 / 1 | 固定 | 311 / 889 |
| 16 / 2 / 4 | Tree-PLRU | 660 / 540 |

每组使用独立软件 tag/访问时间模型核对替换行为，同时核对请求、命中、命中
回应和未命中回应计数；再运行 25000 拍随机 AXI 等待、CPU 背压、flush 和
invalidate。失效后改变 ROM 内容以验证旧行不会再次命中。六类定向错误
覆盖首/末拍 RESP 错误、坏 ID、提前或缺失 RLAST，并确认整行不被错误置为
valid、同地址重取仍发起 AXI 请求。日志在 `build/cache-tests/latest.log`。
