# 仓库协作指南

## 协作范围

本仓库是由 Git 子模块组成的 RISC-V 软硬件联合验证工作区。组件有独立边界，但多数功能需要在本工作区集成验证，单组件编译通过不能替代系统测试。

- 修改前检查根仓库和相关子模块的 `git status`，保留用户已有改动。组件版本以父仓库记录的子模块提交为准，行为以源码和 Makefile 为准。
- 本文件约束整个工作区；进入子目录后同时遵循更具体的 `AGENTS.md`，例如 `abstract-machine/AGENTS.md` 和 `ysyx-soc/ysyxSoC/AGENTS.md`。
- 修改归属对应组件，保持邻近代码风格，避免无关重构、格式化和依赖版本更新。
- **未获用户明确授意，不得手动提交任何改动，包括子模块提交和父仓库指针提交。测试通过 Makefile 自动触发的追踪提交属于正常流程，应保留；不要绕过，也不要另行补提交。**

## 组件与接口边界

| 组件 | 功能与对外边界 |
| --- | --- |
| `riscv-core/` | RV32E/RV32I RTL；向 SoC 包装提供核心顶层、访存接口和退休调试信号，不负责宿主运行控制。 |
| `mini-soc/` | 核心的轻量 Verilator 仿真环境，提供存储器和设备模型，将 RTL 行为适配为 runner DUT：`build/npc.so`。 |
| `ysyx-soc/` | 完整 SoC 仿真与板级交互，将核心接入 SoC 总线、外设和 NVBoard，提供 DUT：`build/soc.so`；依赖位于其 `ysyxSoC/`、`nvboard/` 子目录。 |
| `riscv-nemu/`、`diff-spike/` | 软件执行模型，通过统一 ABI 提供 `build/nemu.so` 和可选的 `build/spike.so`，用于参考执行与差分验证。 |
| `riscv-runner/` | 发布平台契约，加载镜像与模型，负责运行、退休边界差分、调试和轨迹记录；设备行为由模型负责。 |
| `abstract-machine/` | AM 运行时与平台适配，消费平台契约，向应用提供 AM API，并将程序构建为 runner 可加载的裸机镜像。 |
| `am-kernels/` | 消费 AM API 的测试、内核和基准程序，提供系统验证工作负载。 |
| `一生一芯学习记录/` | 中文学习笔记与留存实验资料，不参与构建接口。 |

跨组件修改须同时核对接口两端：

- **模型 ABI**：`riscv-runner/api/include/riscv_sim_api.h` 定义模型生命周期、镜像加载、执行和退休行为。runner 按退休边界比较 DUT 与 REF，不按时钟周期对齐；ABI 变更须同步调用方与实现方。
- **平台契约**：由 runner 的 Kconfig、`.config` 和生成脚本维护，发布到 `riscv-runner/api/generated/rv_contract.{h,mk}`、`rv_contract_pkg.sv`。模型、RTL 构建和 AM 必须使用一致的 ISA、地址布局及设备配置；消费者不自行生成兄弟仓库的契约，禁止手改生成物。
- **硬件集成**：mini-soc 的仿真顶层与完整 SoC 的 AXI 接入路径不同；影响总线、缓存或外设的变更必须验证实际受影响的路径，不能仅凭 `DUT=npc` 通过就判定 `DUT=soc` 正确。

## 配置与构建入口

以下命令从工作区根目录执行。缺少依赖仓库时使用 `./init.sh` 初始化；根 Makefile 负责自动追踪，构建和测试从子项目 Makefile 进入。

```sh
export YSYX_HOME="$PWD"
export AM_HOME="$PWD/abstract-machine"
export RISCV_CORE_HOME="$PWD/riscv-core"
make -C riscv-runner contract
```

保留已有 `.config`；调整配置使用 `make -C riscv-runner menuconfig`，仅在明确需要重置时使用 `config CONFIG=...`。配置变化后同步契约，重建受影响的模型和镜像。`ARCH=runner` 从契约选择 RV32E/RV32I，默认裸机工具链前缀为 `riscv64-unknown-elf-`。

AM 的 `make ... run` 会构建镜像并调用 runner，runner 自动构建所选内置模型。`DUT` 支持 `nemu/npc/soc`，内置 `REF` 为 `nemu`；可选 Spike 需先 `make -C diff-spike build`，再以 `RUNNER_REF` 指定共享库绝对路径。完整 SoC 首次构建或 Chisel 变更后先执行 `make -C ysyx-soc ysyxsoc`。其他调试、波形和轨迹参数见 `make -C riscv-runner help`。

## 系统验证

默认先用 **cpu-tests 的 dummy 冒烟测试**，再用 **RT-Thread 功能测试**。沿用当前契约，通过 Makefile 运行并让根 Makefile 自动追踪提交。以下以 mini-soc 对 NEMU 差分为例；完整 SoC 验证改用 `DUT=soc`。

```sh
# 冒烟：仅运行 dummy
make -C am-kernels/tests/cpu-tests ARCH=runner ALL=dummy DUT=npc REF=nemu run

# 功能：RT-Thread，输出完成后需要主动结束
make -C am-kernels/rt-thread-am/bsp/abstract-machine ARCH=runner DUT=npc REF=nemu run
```

- dummy 应正常结束，核对 runner 诊断和测试汇总中的 `PASS`。cpu-tests 的外层 Makefile 会收集子测试失败，不能只凭外层 make 的退出码判定成功。
- RT-Thread 不会自动停止。确认启动信息、当前脚本命令的完整输出和 shell 提示符，并检查无差分错误后，关闭仿真窗口或向本次 runner 进程发送 `SIGINT`；保留外层 make 运行，让它完成自动追踪。记录输出是否符合预期及主动中断原因；`INTERRUPTED`、退出码 130 或追踪提交中的 `FAIL` 标签本身不代表功能失败，也不能充当功能通过证据。
- RTL、总线、ABI 或契约变化，除联合测试外还应执行 `make -C riscv-core check RVE=1`（`CONFIG_RVE=y` 用 `1`，`n` 用 `0`），并对受影响包装执行 `make -C mini-soc lint` 或 `make -C ysyx-soc lint`。
- I-cache 变化追加 `make -C riscv-core formal-icache`；缓存替换或地址划分变化同时核对 RTL 与 `riscv-core/cachesim/` 的规则。这些局部检查不能替代联合测试。
- 按变更补充相关测试；dummy 与 RT-Thread 不等于完整 ISA、异常或时序覆盖。纯文档修改只核对路径、命令和差异，无需运行硬件测试。

构建产物、临时日志和波形放在对应组件的 `build/` 下，契约生成物保留在 `api/generated/`；不要手改或手动提交可再生产物。交付说明写清受影响组件、接口变化、实际验证命令与结果，并注明未验证的路径或环境限制。
