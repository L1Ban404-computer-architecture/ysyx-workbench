# ysyx-workbench：RISC-V 软硬件协同验证工作区

这是一个以 **RV32E/RV32I 处理器 RTL、SoC 包装、软件镜像和差分验证** 为主线的工作区。它将教学型 AbstractMachine（AM）软件栈与独立的 RISC-V RTL 核心、NEMU/Spike 参考模型和动态加载运行器放在同一版本集合中；代码是各组件行为的唯一准则，本文档描述的是当前仓库实际的组织方式。

## 快速开始

克隆时请包含子模块，或在已有工作区执行：

```bash
./init.sh
export AM_HOME="$PWD/abstract-machine"
export RISCV_CORE_HOME="$PWD/riscv-core"
make -C riscv-runner contract
make -C am-kernels/kernels/hello ARCH=runner
make -C riscv-runner run IMAGE=../am-kernels/kernels/hello/build/hello-runner.bin DUT=npc REF=nemu
```

最后一条会构建运行器、所选 DUT 和参考模型，并在退休边界比较它们。实际镜像名以 AM 平台脚本生成结果为准；先执行 `make -C riscv-runner help` 可查看可用模型和运行参数。

## 全局架构

```text
 am-kernels（测试、内核、基准）
              │  通过 AbstractMachine 编译为裸机 ELF/bin
              ▼
 abstract-machine ───────────► 镜像（PMEM 起始地址由平台契约决定）
                                      │
                                      ▼
                           riscv-runner（加载器、比较器、调试入口）
                           │ 平台 ABI / 哈希          │ 动态库 ABI
               ┌───────────┴───────────┐              │
               ▼                       ▼              ▼
        riscv-nemu（参考解释器）  diff-spike（可选参考） mini-soc（DUT SoC）
                                                           │ Verilator
                                                           ▼
                                                    riscv-core（RV32E/RV32I RTL）
```

差分比较不是按周期对齐：DUT 和参考模型各自执行，runner 在**退休/陷阱事件**处比较 PC、指令、寄存器写回及相关副作用。这样允许 RTL 流水线和解释器有不同的时序。

## 项目地图

| 目录 | 角色 | 主要产物/入口 |
| --- | --- | --- |
| `riscv-core` | 可综合的 RV32E/RV32I 五级流水线 RTL | `make check`、`make verilator` |
| `mini-soc` | 核心的 Verilator SoC 与 runner DUT ABI | `build/npc.so` |
| `riscv-nemu` | 面向 runner ABI 的 NEMU 参考模型 | `build/nemu.so` |
| `diff-spike` | Spike 的 runner ABI 封装（可选参考） | `build/spike.so` |
| `riscv-runner` | 平台契约、模型加载、运行与 DiffTest | `make contract/build/run` |
| `abstract-machine` | 当前使用的精简 AM 运行时和构建规则 | 被用户程序 include |
| `am-kernels` | AM 测试、演示、内核和基准程序 | 各子目录 `Makefile` |
| `abstract-machine-back` | 保留的多 ISA/平台 AM 基线 | 历史兼容与对照 |
| `nvboard` | 基于 SDL2 的 Verilator 板级交互库 | `scripts/nvboard.mk` |
| `ysyxSoC` | Chisel/Rocket-Chip 生态的较完整 SoC | `make verilog` |

`docs/架构与工作流.md` 说明跨项目的数据流、契约生成及常见构建顺序。每个一级项目根目录均有中文 README；原有无扩展名的 `README` 已统一替换为 `README.md`。

## 依赖

基础环境为 Linux/macOS shell、Git、GNU Make、Python 3、GCC/G++（C++17）。验证链还需要：

- Verilator（`riscv-core`/`mini-soc`）；波形 FST 额外需要 `lz4`、`zlib`；
- RISC-V GNU 工具链（编译裸机 AM 程序，常用前缀为 `riscv64-linux-gnu-`）；
- `dlopen` 所在系统动态链接库（runner）；
- 可选：`menuconfig` 的 ncurses 开发包、Spike 构建依赖（Autotools、Boost 等）、NVBoard 的 SDL2/SDL2_image/SDL2_ttf、ysyxSoC 的 JDK、Mill、网络可获取的 Chisel/FIRTool 依赖。

不同机器上的工具链前缀和安装包名可能不同；以各子项目 README 中的命令和错误提示为准。

## RV32E 默认与双模式验证

新配置默认 RV32E（16 个 GPR），AM 的 `ARCH=runner` 自动使用
`-march=rv32e_zicsr -mabi=ilp32e`。已有 `.config` 保留用户选择；需要切换时运行：

```bash
make -C riscv-runner config CONFIG=configs/riscv32e_defconfig
# 切回 RV32I：CONFIG=configs/riscv32_defconfig
```

defconfig 会重置平台设置；保留自定义地址和设备时使用 `menuconfig` 修改 RVE。
所有消费者必须使用同一契约重建，镜像也须重新生成。独立 RTL 构建默认
`make -C riscv-core check RVE=1`，RV32I 使用 `RVE=0`；SoC 自动从契约取值。

## 构建与端到端验证

以下命令从工作台根目录运行，使用当前契约构建模型与 hello 镜像。独立 core
检查的 RVE 取自同一契约；切换 ISA 后应重新执行这些构建与运行步骤。

```bash
export RISCV_CORE_HOME="$PWD/riscv-core"
export AM_HOME="$PWD/abstract-machine"
make -C riscv-runner contract
rve=$(sed -n 's/^CONFIG_RVE=//p' riscv-runner/api/generated/rv_contract.mk)
make -C riscv-core check RVE="$([ "$rve" = y ] && echo 1 || echo 0)"
make -C mini-soc lint build
make -C riscv-nemu SHARE=1 build
make -C riscv-runner build
make -C am-kernels/kernels/hello ARCH=runner image
SDL_VIDEODRIVER=dummy riscv-runner/build/sim-runner \
  --dut "$PWD/mini-soc/build/npc.so" \
  --ref "$PWD/riscv-nemu/build/nemu.so" \
  --image "$PWD/am-kernels/kernels/hello/build/hello-runner.bin" \
  --log-dir "$PWD/riscv-runner/build/hello-validation"
```

runner 退出码为 0 且报告 PASS 表示本次 hello 差分通过；这不等同于完整 ISA
或异常路径覆盖。运行日志保存在指定的 `build/` 目录。这里直接调用 runner
可执行文件，不触发 `make run` 的自动 Git 提交。
