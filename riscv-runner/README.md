# riscv-runner：ysyxSoC 平台契约与退休级 DiffTest

riscv-runner 是 RV32/RV32E 验证工作流的控制中心。它加载符合稳定 C ABI 的
DUT 和可选 reference，为两者装载同一镜像，并以退休事件而非周期作为比较边界。

~~~text
Kconfig ──► 完整 .config ──► api/generated（C / Make / SV 契约）
                    │
镜像 ──► sim-runner ─┼── DUT（nemu / npc / soc / 自定义动态库）
                    └── REF（可选：nemu / 自定义动态库）
                              │
                    每次退休：校验 / DiffTest / Trace / Watchpoint
~~~

## 快速开始

~~~bash
make menuconfig
make config CONFIG=configs/riscv32e_defconfig
make contract
make build
make run IMAGE=/path/to/program.bin DUT=npc REF=nemu
make run IMAGE=/path/to/program.bin DUT=npc WAVE=1
make wave DUT=npc
make help
~~~

`make help` 是 Make 入口和运行变量的完整清单；`build/sim-runner --help` 列出
runner 自身的命令行参数。内置 DUT `nemu`、`npc`、`soc` 分别映射到工作台中的
NEMU、mini-soc 和 ysyx-soc 动态库，内置 reference 只有 `nemu`。也可通过
`RUNNER_DUT`、`RUNNER_REF` 直接传入共享库路径，此时不会触发内置模型自动构建。
`make run` 只构建所需的内置模型，DUT 与 reference 相同时只构建一次；
运行参数由 runner 校验，`WAVE` 由对应模型的构建规则处理。

波形生成与查看是两个独立步骤。`make run ... WAVE=1` 只为内置 `npc` 或 `soc`
生成 `LOG_DIR/dut-<DUT>-wave.fst`，普通 `run` 不生成也不打开波形。生成完成后，
`make wave DUT=npc` 或 `make wave DUT=soc` 使用对应的 Surfer 命令文件
在前台打开已有 FST。也可以用 `WAVE_FILE=/path/to/trace.fst` 和
`WAVE_SCRIPT=/path/to/layout.sucl` 覆盖两者；文件不存在时 `wave` 直接失败，不会
自动执行仿真。`SURFER` 可用于覆盖查看器命令。

项目要求 Linux/POSIX、C++17、GNU Make 4.3+、Python 3、Flex、Bison；
`menuconfig` 还需要 ncurses 开发库。

## 平台契约

- `api/include/riscv_sim_api.h`：模型共享的 C ABI；
- `Kconfig`、`kconfig/`：RV32/RV32E 核心、存储器和设备配置；
- `configs/`：只记录架构选择的最小 RV32/RV32E 预设；
- `scripts/contract.py`：展开、校验并发布完整平台契约；
- `api/generated/`：C、Make、SystemVerilog 三种只读生成视图；
- `src/`、`include/`：runner、DiffTest、SDB、日志和 Trace。

`.config` 始终是 Kconfig 展开后的完整配置。配置命令先在临时目录完成展开和地址图
校验，再按内容发布三种契约视图；内容不变时保留时间戳。平台 ID 是完整配置的
FNV-1a 哈希，runner 在创建模型前检查 ABI 版本和平台 ID。

ABI v14 的退休 trace 不包含 model 运行状态。model 只上报架构行为；runner 在
完成 DiffTest 后识别 RV32 `ebreak`，并用退休写回维护的 `a0` 判断 PASS/FAIL。
公开枚举必须为 32 位；公共头会在 `-fshort-enums` 等不兼容编译方式下直接报错。

## 调试与 Trace

`--sdb` 或 `make run ... SDB=1` 进入交互调试器。输入 `help` 可查看全部命令；
常用命令包括 `c`、`si [N]`、`info r`、`info s`、`x N ADDR`、`w EXPR`、`info w`、
`d ID` 和 `q`。

表达式采用无符号 RV32 语义，支持常量、`$pc`、`$xN`、常见算术/逻辑运算、
`mem8/16/32(EXPR)` 和 `*EXPR`。观察点在表达式结果变化或求值失败时暂停。
寄存器与内存调试读取是彼此独立的可选 ABI，缺少某项能力只影响对应命令。

`--trace-reg` 和 `--trace-mem=ADDR[,N]` 直接过滤退休事件；内存目标同时观察
退休的读和写，命中记录使用 model 随退休 trace 提供的 `instid` 标识边界；
RTL DUT 可直接用该编号与波形中的 `debug_retire_instid` 对照。runner 将
`instid` 视为不透明值，不校验起始值或连续性，也不在 DUT/REF 之间比较。
trace 内存目标必须完整位于 RV32 地址空间 `[0, 2^32)`；非法目标属于命令行错误，
在日志和模型初始化前返回。

`--insttrace`（Makefile 对应 `INSTTRACE=1`）将 DUT 的完整退休指令序列写入
`LOG_DIR/runner-insttrace.bin`，供离线 I-cache、分支预测及后续前端策略评估使用。
每条通过退休校验和 DiffTest 的指令写出一条记录，包括结束程序的 `ebreak`；
写入或最终刷新失败会使运行结果变为 FAIL。格式定义见
[`api/include/riscv_insttrace.h`](api/include/riscv_insttrace.h)，独立于模型 ABI。

v1 面向 RV32I/RV32E，所有整数为小端，字段连续排列，无结构体填充。
文件头固定 24 字节：

| 字段 | 类型／值 |
| --- | --- |
| magic | 4 字节 `ITRC` |
| version、header_size、record_size | 各 `uint16`，分别为 1、24、26 |
| xlen、instruction_bytes | 各 `uint8`，分别为 32、4 |
| gpr_count | `uint32`，16 或 32 |
| platform_id | `uint64`，采集时的平台契约 ID |

每条记录固定 26 字节：

| 字段 | 类型／语义 |
| --- | --- |
| instid | `uint64`，模型提供的关联编号，可能有空洞 |
| pc、instr | 各 `uint32`，退休 PC 与原始指令编码 |
| next_pc | `uint32`，有效退休 redirect 的目标，否则为 `pc+4` |
| target | `uint32`，条件分支/JAL 的编码目标；JALR 使用 `next_pc`；其他为 0 |
| kind | `uint8`，0 普通、1 条件分支、2 JAL、3 JALR |
| taken | `uint8`，条件分支保存方向，JAL/JALR 为 1，其他为 0 |

控制流分类遵守当前 ISA 的编码及寄存器范围；非法编码作为普通记录保留原始
PC、指令和下一 PC。未跳转的条件分支仍保留编码目标。目标恰为 `pc+4` 且
model 省略 redirect 时，runner 通过可选 GPR 调试读取判断条件；缺少所需能力
会明确报错。JALR 使用退休后的下一 PC，避免 `rd==rs1` 时源寄存器已被覆盖。
call/return、FENCE.I 等信息可从原始编码解码。

insttrace 保留异常入口、异常返回等下一 PC，但现有 ABI 没有独立 trap 标志，
无法可靠区分所有分支/JAL/JALR 自身触发的异常。预测评估面向正常控制流；
轨迹不包含周期、预测结果、cache 命中或错误路径访问。指令数量按记录数计算，
不能用 `instid` 差值推算。

通过 AM 应用采集：

~~~bash
make -C ../am-kernels/tests/cpu-tests ARCH=runner ALL=dummy DUT=npc REF=nemu INSTTRACE=1 run
~~~

Python 可用 `struct.unpack('<4sHHHBBIQ', data[:24])` 读取文件头，校验后用
`struct.iter_unpack('<QIIIIBB', data[24:])` 读取记录。旧 pctrace、btrace 的开关和
格式已删除，历史日志须重新采集。

`riscv-core/sim/icache` 和 `riscv-core/sim/branch` 共用 `sim/common` 的退休轨迹读取器。
I-cache 按 PC 回放；分支仿真额外校验控制流语义。两个 C++ 程序均读取一个 JSON
配置并写出一个 JSON 结果，配置包含 `trace` 和 `parameters`，结果包含原始 `config`
及 `metrics`；零分母比率为 JSON `null`。

~~~bash
# 按各自默认 JSON 配置执行一次
make -C ../riscv-core run MODEL=branch
make -C ../riscv-core run MODEL=icache
# 一键生成参数、扫描并绘图
make -C ../riscv-core scan MODEL=branch
make -C ../riscv-core scan MODEL=icache
~~~

扫描范围通过 `SCAN_ARGS` 传递。I-cache 默认枚举 64～256 字节的数据容量、最多 8 路，
仅扫描 `rr`；可用 `--bytes-min`、`--bytes-max`、`--ways-max` 和
`--policies rr plru` 调整约束。分支预测固定扫描 `bimodal`，默认按
`--ff-min 96 --ff-max 192` 枚举 BTB、替换状态和 BHT 的总存储位数，
PC 标签和目标地址分别使用候选位宽 `--pc-bits 8 12 16 20`、
`--target-bits 8 12 16 20 24`，可传入其它候选值。单次默认配置的 PC 标签仍为 10 位，
如需在扫描中覆盖该配置，应将 10 加入 `--pc-bits`。
RTL 默认 I-cache 数据容量为
128 字节；分支预测器的表项和替换状态合计 142 位，不含流水线寄存器。

轨迹采集封装在 C++ `insttrace_reader` 中：文件缺失时固定执行 NEMU microbench train，
已有轨迹复用；两种仿真默认共享 `build/sim/shared/runner-insttrace.bin`。
每次 I-cache 单点执行都会自行综合并将面积、频率和时序指标写入结果 JSON。
各模型的 `generate.py` 负责参数空间，共享的 `run.py` 和 `plot.py` 读取 JSON 配置与结果。
离线回放不要求当前平台契约与采集时相同。项目根 Makefile 提供
`build`、`check`、`perf`、`formal-icache`、`run`、`scan`、`clean`，并转发业务命令到
对应的 `sim/`、`rtl/`、`formal/icache/` Makefile；子目录不提供独立的 `build`、`clean`。
`MODEL` 默认为 `branch`。所有产物集中在 `riscv-core/build/`，其中离线仿真位于
`build/sim/`，RTL 综合位于 `build/rtl/perf/`，形式化位于 `build/formal/icache/`。

`--mtrace`（`MTRACE=1`）继续将每次退休 load/store 的地址写入
`LOG_DIR/runner-mtrace.bin`，格式为无文件头的小端 `uint32` 流。它不区分读写，
包含 MMIO，不包含取指、推测或未退休访存；记录序号不能与 insttrace 一一对齐。

更完整的 ABI、DiffTest skip、行为回放与平台字段语义见
[`api/接口说明.md`](api/接口说明.md)。

## 结果与退出码

进入指令执行循环后的所有终止路径都会输出统一摘要。启动阶段的参数、文件、日志、
动态库或平台握手失败直接输出诊断，不伪造退休摘要。退出码为：

- `0`：PASS，程序以 `a0=0` 执行 `ebreak`；
- `1`：FAIL，模型、DiffTest、退休协议或运行期 I/O 错误；
- `2`：命令行或平台契约错误；
- `130`：Ctrl-C、SDB 退出、输入关闭或 model 返回 `ECANCELED`。

`ebreak` 时 `a0` 非零也返回 1。CSR 只作为退休后的架构快照，不用于判断当前指令
是否触发异常或决定 runner 是否退出。

DiffTest mismatch 会先给出首个具有比较语义的差异字段，随后分别打印 DUT 和
reference 的完整退休轨迹，包括各自独立的 `instid`、指令、GPR/内存提交、控制流
重定向和 CSR。非法 reference trace 也会与 DUT trace 一起输出，并标记具体的协议
错误；若 reference API 在产生 trace 前返回错误，摘要会明确显示 reference retire
不可用，而不会把 DUT trace 误作 reference 信息。

因此 `make run` 只有在 runner 真正返回 PASS 时才记录 PASS。

## ISA 选择与验证

新配置与默认预设均选择 RV32E；显式 `configs/riscv32_defconfig` 保留 RV32I。
已有 `.config` 不被默认值覆盖。切换 ISA 后须重新构建 runner、模型和 AM 镜像。
构建与差分验证命令见工作台根目录 README 的“构建与端到端验证”；
直接调用 `build/sim-runner` 可运行差分而不触发 Make 入口的自动 Git 提交。
