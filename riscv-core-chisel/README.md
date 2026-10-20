# riscv-core-chisel

使用 Chisel 实现 `riscv-core` 的硬件功能，并保留 `riscv_core_sim`、
`ysyx_25080230` 的宿主和 SoC 接口。所有构建和测试入口位于本目录；其它组件
不需要添加对本目录的引用。

## 生成与检查

从工作区根目录执行：

```sh
make -C riscv-core-chisel generate
make -C riscv-core-chisel check
make -C riscv-core-chisel test-units
make -C riscv-core-chisel test-core
make -C riscv-core-chisel lint-npc
make -C riscv-core-chisel lint-soc
```

`generate` 调用 `mill --no-server core.run <输出目录> <RVE>`。`RVE` 默认读取
`riscv-runner/.config`；`RVE=1` 生成 RV32E，`RVE=0` 生成 RV32I。生成物位于
`build/generated/rve0/rtl/` 或 `build/generated/rve1/rtl/`，filelist 自动发现
SystemVerilog，并把 package、interface 放在模块之前。`check` 使用原工程同样
的 Yosys/slang 前端，可通过 `TOP=riscv_core_sim` 切换检查顶层。
`test-units` 使用同一组输入比较 Chisel 与原 SystemVerilog 的译码及 CSR 行为，
产物位于 `build/units/rve*/`。
`test-core` 在不同总线延迟下检查前递、CSR、分支、FENCE.I 和精确异常，
同时检查异常后的年轻 store 不产生副作用；产物位于 `build/core-tests/rve*/`。

`lint-npc` 和 `lint-soc` 复用 mini-soc、完整 SoC 的真实构建配置。完整 SoC
首次使用前需要准备原有 SoC 的外设 RTL：

```sh
make -C ysyx-soc ysyxsoc
```

工具依赖沿用工作区：Mill、JDK、Verilator、Yosys/slang、RISC-V 裸机工具链，
以及模型 Makefile 要求的 SDL2/NVBoard 依赖。`formal-icache` 额外依赖
SymbiYosys 和 Bitwuzla，并复用 `riscv-core/formal/icache/` 的 20 拍有界取指
一致性测试。该入口单独生成 8 字节行的缓存并适配原有验证接口，原组件只提供
协议类型和验证环境。局部检查不替代下面的联合测试。

`make doctor` 可以查看工具位置和当前 ISA。已有依赖缓存的环境可通过
`COURSIER_CACHE=/path/to/cache` 指定 Coursier 缓存；该变量会传给 Mill，
未设置时沿用工具默认值。

## 复用现有验证环境

```sh
# 默认 mini-soc 与 NEMU 差分，先跑 dummy。
make -C riscv-core-chisel smoke

# 全部 cpu-tests，或按原有名称选取测试。
make -C riscv-core-chisel cpu-tests
make -C riscv-core-chisel cpu-tests ALL="add load-store"

# 检查 RT-Thread 启动、当前 help 脚本及返回的 shell 提示符后主动结束。
make -C riscv-core-chisel rt-thread-check

# 完整 SoC 的实际 AXI/I-cache/CLINT 路径。
make -C riscv-core-chisel smoke DUT=soc
make -C riscv-core-chisel rt-thread-check DUT=soc TIMEOUT=300

# 自行操作 RT-Thread 时使用交互入口。
make -C riscv-core-chisel rt-thread
```

测试先让 runner 同步已有配置的平台契约，并核对 Chisel 的 `RVE`。系统测试
不允许 ISA 与契约不同；需要切换 ISA 时先在 runner 中执行 `menuconfig`，再
重新构建镜像。`generate`、`check` 可以显式指定另一种 `RVE` 做局部检查。

模型构建向原 Makefile 传入本目录生成的 `RISCV_CORE_HOME`、`CORE_FILELIST`
和隔离的 `BUILD_DIR`。新的 `npc.so`、`soc.so` 分别位于
`build/models/rve*/npc/`、`build/models/rve*/soc/`，不会覆盖原模型缓存。
测试通过绝对路径 `RUNNER_DUT` 加载该动态库，同时保留 `DUT=npc/soc`、
`REF=nemu` 和正常的 AM/runner 测试、根 Makefile 自动追踪流程。
AM 程序和参考模型仍由原有 Makefile 在其所属组件的 `build/` 中构建。

`cpu-tests` 的外层 Makefile 会收集子测试失败，因此新增入口同时核对测试
汇总中的每项 `PASS`，以及 runner 的测试结果；外层 make 返回零不能单独
判定成功。控制台日志保存在 `build/log/rve*/<DUT>/`，runner 的详细日志在
其中的 `runner/`，批量 cpu-tests 会复用该详细日志目录。

RT-Thread 不会自动退出。`rt-thread-check` 适配当前 BSP 的 `help\n` 启动
脚本，等到 `Hello RISC-V!`、完整命令帮助和之后的 shell 提示符，再只向本次
`sim-runner` 发送 `SIGINT`，保留外层 make 完成自动追踪。脚本有变更时使用
`rt-thread` 检查新的完整输出。超时或差分失败均使检查失败；主动结束对应的
`INTERRUPTED`、130 和追踪 `FAIL` 标签本身不是 CPU 功能失败，也不单独作为
功能通过证据。交互入口同样应在检查输出后仅结束 runner，或关闭仿真窗口。

`WAVE=1` 传给模型构建以启用波形，运行阶段通过 `RUNNER_DUT` 直接加载该
模型；测试日志目录中保留模型产生的波形。`make clean` 只清理本目录的
`build/` 和 Mill `out/`。
