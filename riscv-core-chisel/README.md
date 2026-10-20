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
make -C riscv-core-chisel test-components
make -C riscv-core-chisel test-cache
make -C riscv-core-chisel test-abi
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
`test-components` 随机检查数据 AXI 适配器的独立 AW/W 握手、同拍响应、错误
返回和背压，以及分支预测器的查找、更新、替换和失效。
`test-abi` 使用双 CoreBus 消费者分别检查调试和 `SYNTHESIS` 模式的直接核心
接口，并与原核心比较公开端口、CoreBus 参数、枚举编码和退休/性能结构的
位宽与打包布局；日志位于 `build/abi/rve*/`。这些局部测试保留 Verilator 的
默认告警失败行为，避免新增告警被忽略。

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

## 实现边界与结构

实现保留 IF/ID/EX/MEM/WB 五级顺序流水：IF/ID 使用两项无直通 `Queue`，
其余边界使用允许同拍出入的一项 `Queue`；ID 按 EX、MEM、WB 的顺序前递，
最新生产者未就绪时阻塞。CSR 和精确异常统一在 WB 提交，FENCE.I 等待旧事务
排空，再失效取指状态并重取。`Core.scala` 按提交端到取指端组织连接，使反压
和精确改道的优先级可以直接追踪。
退休观察字段随流水事务一起传递，供宿主调试使用；原核心的观察器使用独立
影子队列。这不改变流水级和提交边界，面积或周期性能需另行测量。兼容包装
在 `SYNTHESIS` 下断开调试/性能输出，让综合工具消除仅供观察的逻辑。

硬件源码位于 `src/main/scala/riscv/`：

| 文件 | 责任 |
| --- | --- |
| `Types.scala` | CoreBus、流水事务与退休/性能观察类型 |
| `Decode.scala`、`CsrFile.scala` | RV32I/E + Zicsr + Zifencei、M-mode CSR 与异常状态 |
| `Core.scala` | 五级流水、GPR、前递、访存整理和退休观察 |
| `BranchPredictor.scala` | 全 PC 标签 BTB，BTFN，JAL 预测，空项优先和轮转分配 |
| `ICache.scala` | 组相联指令缓存、关键字先返回的 WRAP 回填、flush/失效、三种替换策略 |
| `Bus.scala`、`System.scala` | 地址路由、只读 CLINT、AXI 适配/仲裁及可选突发拆分 |
| `Generate.scala` | 固定 Scala/Chisel 工具版本的 RTL 生成入口 |

事务使用 `Bundle`、`Decoupled` 和 `ChiselEnum`，缓冲复用 Chisel `Queue`，
存储阵列使用 `Mem`，选择逻辑复用 `MuxLookup`、`Mux1H` 与 `PriorityEncoder`。
Scala 参数在展开时决定 RV32E/I、BTB 几何、缓存几何和替换策略；不另写 FIFO
或运行期配置硬件。工具版本固定为 Mill 0.12.4、Scala 2.13.18、Chisel 7.13.0；
匹配的 firtool 为 1.149.0，可通过 `CHISEL_FIRTOOL_PATH` 指定其 `bin/` 目录。

支持 RV32I 或 RV32E 的全部整数指令、六种 CSR 操作、ECALL、EBREAK、MRET、
FENCE 和 FENCE.I，以及取指/数据访问故障、地址未对齐、非法指令等同步异常。
CSR 集合与原核心一致：`mstatus/mtvec/mepc/mcause/mtval/mvendorid/marchid`。
原核心未实现 M/C 扩展或外部中断，本实现沿用该边界。SoC 启动地址仍为
`0x30000000`，CLINT 地址窗口与 AXI ID 保持一致。

父仓库当前记录的原核心版本为 `2481b648`，工作区实际检出为 `7640e617`，
两者均为上述五级架构。迁移保留共同的架构和对外协议，并沿用实际检出版本
的同步复位、ID 前递与 WB CSR 提交结构；没有切换、提交或修改原子模块。
CSRRS/CSRRC 的写意图也沿用实际检出版本：按 rs1/zimm 编号判断，而不是按源值判断；因此用非 x0 寄存器对只读 CSR 发起操作仍按非法指令处理。
原实现和新实现可独立选择，退休按架构结果对齐，周期数不要求完全相同。

生成器提供三个兼容顶层：`riscv_core_impl`（双 CoreBus 与原打包调试接口）、
`riscv_core_sim`（DPI 仿真与平铺宿主输出）、`ysyx_25080230`（固定 SoC 引脚
与宿主观察信号）。`rtl/CoreABI.sv` 仅声明这些公开端口所需的协议类型；内部
流水控制类型保留在 Scala。`scripts/wrappers.py` 只生成连线；`rtl/SimMemory.sv`
只实现仿真 DPI 内存接口。CPU、缓存和片上总线逻辑均由 Chisel 生成，生成产品
无需原核心 RTL 才能构建。原 SystemVerilog 仅用于等价测试和复用验证环境。

`test-core RVE=0/1` 在三组取指/数据延迟及背压下逐条核对退休 PC、指令、
GPR 和全部 CSR，并覆盖相关前递、精确异常、年轻 store 抑制与 FENCE.I 自修改
代码。`test-components` 随机检查 AXI 独立通道握手、错误回应和 BTB 行为。
`test-cache` 用独立 ROM 和替换模型检查四组缓存参数、背压、取消/失效、错误
回填及性能计数；其中包含单字行直接映射和四路 Tree-PLRU。
单独的 `AxiBurstSplitter` 延续原有递增单拍适配语义，不在当前 SoC 路径中使用。

实际验证命令、结果、日志及覆盖范围见 [VALIDATION.md](VALIDATION.md)。
