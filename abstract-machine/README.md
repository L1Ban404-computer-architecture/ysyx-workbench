# AbstractMachine（当前精简版）

AbstractMachine（AM）把裸机程序看到的硬件抽象为一组极小接口：内存与执行、设备 I/O、中断上下文，以及可选的虚拟内存和多处理器能力。本工作区使用它把 `am-kernels` 中的 C/C++ 程序编译为 RISC-V 裸机镜像。

```text
应用/测试的 Makefile
  ├─ SRCS、NAME、ARCH
  ▼
本目录 Makefile ──► am（运行时）+ klib（freestanding C 库） ──► ELF/bin
  └─ scripts/<ARCH>.mk：工具链、链接脚本、平台打包规则
```

## 目录与构建接口

- `am/`：体系结构无关 API、各平台启动代码与设备实现；
- `klib/`：裸机 `libc` 风格的字符串、格式化和内存例程；
- `scripts/isa/`、`scripts/platform/`：ISA、平台、链接和 runner 镜像规则；
- `tools/`：ramdisk 生成、runner 参数注入和契约检查工具。

调用方 `include $(AM_HOME)/Makefile` 后提供 `NAME`、`SRCS`、`ARCH`。常用目标是 `image`（默认）、`archive`、`clean`、`clean-all`。构建输出在调用方的 `build/`：库为 `build/<name>-<arch>.a`，最终程序为 `.elf`，runner 平台会在 ELF 之外生成可装载二进制。

## 环境

需要 GNU Make、Python 3、GCC/G++；RISC-V 目标默认使用带 RV32 multilib
和裸机 C 头文件的 `riscv64-unknown-elf-` GNU 工具链，也可通过
`CROSS_COMPILE=...` 覆盖。设置 `AM_HOME` 指向本目录，例如：

```bash
export AM_HOME=$PWD/abstract-machine
make -C am-kernels/kernels/hello ARCH=runner
```

runner 平台只读取消费相邻 `riscv-runner/api/generated` 中已经发布的
`rv_contract.mk` 和 `rv_contract.h`，不会替 runner 生成或刷新配置。当前支持
`riscv32` 和 `riscv32e`；runner ABI 当前仅支持 RV32，旧契约中的
`CONFIG_RV64` 字段会被明确拒绝。Make 层检查 `.mk` 中 AM 使用的字段，C 层
直接包含 `.h`；两个生成文件之间的一致性由 runner 自身的生成流程保证，AM
不会重复进行成对校验。

runner 通过两级 bootloader 将应用代码和数据加载到 SDRAM，堆使用
SDRAM 剩余空间。二级 bootloader 完成搬运并返回后不再使用，因此运行时栈可复用
整块 SRAM。IOE 提供 UART16550、PS/2 Set-2 键盘和 640×480
`0x00RRGGBB` 线性 framebuffer。VGA CONTROL 字提供宽高，向 SYNC 字写入
非零值后才把后台 framebuffer 提交给扫描输出。硬件在生成前台快照后逐步开放
已经复制的后台地址，因此应用可以在当前帧显示期间继续准备下一帧；ACTIVE 期间
最多排队一个后续提交。CLINT `mtime` 提供以微秒为单位的 uptime，其 timebase
由 runner 契约给出；RTC、audio、disk 和 network 等 ysyx-soc 未提供的设备会报告为
不可用，读取返回确定性安全值且写入忽略。

执行时可以直接选择共享库基名，例如 `make ARCH=runner DUT=npc REF=nemu run`。
`nemu`、`npc`、`soc` 分别对应相邻工程产生的 `nemu.so`、`npc.so`、
`soc.so`；AM 只转发这两个选择，共享库路径和构建由 riscv-runner 统一处理。
`npc` 和 `soc` 目前仅支持 DUT role，因此差分测试通常使用 `REF=nemu`。

需要波形时先执行 `make ARCH=runner DUT=npc run WAVE=1`，它固定生成
`build/log/dut-npc-wave.fst`；随后用 `make ARCH=runner DUT=npc wave` 在前台打开。
`soc` 始终使用 NVBoard 板级层次脚本，也可通过 `WAVE_FILE` 和 `WAVE_SCRIPT`
打开其他已有 FST。`wave` 不构建镜像或启动仿真，文件不存在时直接报错。

runner 平台在进入 `main` 前安装 `cte_init(NULL)`。应用未注册事件处理器时，ECALL
按自陷语义推进并返回；其他异常根据 `mcause` 打印
`mcause/mepc/mtval/mstatus` 快照，再用一条简短的 panic message 说明原因并执行
EBREAK；runner 据此报告失败。应用随后调用 `cte_init(handler)` 会正常替换
兜底处理器，并抑制 AM 的兜底报告。

## 正式支持边界

| 构建入口 | ISA/执行环境 | 当前能力 |
| --- | --- | --- |
| `ARCH=runner` | RV32I、RV32E | Flash 两级加载至 SRAM/SDRAM、UART16550、CLINT timer、PS/2、VGA framebuffer、基本异常和上下文；RTC/VME/MPE 不支持 |
| `ARCH=native` | Linux 宿主 | timer、input、GPU、UART、audio、可选 disk，以及现有 CTE/VME/MPE 模拟 |

runner 是单核平台，`cpu_count()` 固定为 1；`atomic_xchg()` 通过关中断临界区
提供单核原子交换。无法映射到标准 AM DEVREG 的 SPI、GPIO 等设备可由应用按
runner 契约直接访问，本项目不扩展 `amdev.h`。

klib 的 `malloc()` 是只增长的简易分配器，`free()` 不回收空间，适合生命周期
与裸机程序一致的分配场景。runner 的 `mainargs` 预留 64 字节，参数使用 UTF-8
编码并且必须少于 64 字节，以保留结尾的 NUL。

当前精简版的主要目标是与 `riscv-runner` 协作；需要 NEMU、QEMU、NPC、Logisim、x86/MIPS/LoongArch 等更广泛历史平台时，请参阅相邻的 `abstract-machine-back`。

## ISA 选择与验证

runner 新配置默认 RV32E，`ARCH=runner` 自动选择 `rv32e_zicsr/ilp32e`；
RV32I 配置选择 `rv32i_zicsr/ilp32`。切换契约后重新构建镜像即可，AM 与 klib
的契约构建戳会使旧 ISA 对象失效。

使用 `am-kernels/kernels/hello` 或保留的 `am-kernels/tests` 工作负载构建镜像，
再通过 runner 执行差分。完整命令见工作台根目录 README 的“构建与端到端验证”。
宿主平台可用 `ARCH=native` 构建和运行 hello；需要 GCC 和 SDL2 开发工具。
