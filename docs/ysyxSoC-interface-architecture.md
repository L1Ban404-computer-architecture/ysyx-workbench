# ysyxSoC 总线、存储与外设接口架构

本文描述当前 `ysyx-soc` 工作分支所集成的 `ysyxSoC` 接口契约，目标是为后续修改 NEMU、mini-soc 以及 runner 提供一份共同的地址空间和设备接口基线。

本文只关心模块边界、总线协议、地址窗口、寄存器和物理引脚，不解释仲裁器、控制器或 CPU 流水线的内部实现。文中的“已声明接口”和“当前实现状态”是两件事：部分地址窗口已经由 SoC 声明，但随仓库提供的 RTL 仍是占位实现。

## 1. 当前构建基线

当前 `ysyxSoCTop` 使用以下配置：

- `hasChipLink = false`：不启用 ChipLink，也没有外部 DMA/存储访问通道。
- `sdramUseAXI = false`：SDRAM 控制器挂在 APB 总线上，而不是直接挂在主 AXI 总线上。
- CPU 复位为高电平有效；SoC 会将 CPU 复位额外同步延长约 10 个周期。
- CPU 复位入口为 `0x3000_0000`。
- 外部中断在 `ysyxSoCFull` 中固定为 0；UART/SPI 自身产生的中断也没有接到 CPU。
- 当前 CPU 的 AXI slave/DMA 接口没有功能。

因此，当前软件应按照“单核、轮询外设、无定时器中断、从 Flash 窗口启动”的平台来理解。

## 2. 总体连接关系

```text
                         32-bit AXI4 master
CPU ----------------------------------------------------+
                                                        |
                                                        v
                                              primary AXI crossbar
                                                        |
                                          AXI4Fragmenter/UserYanker
                                                        |
                                                        v
                                             secondary AXI crossbar
                                              /          |          \
                                             /           |           \
                                  MROM (AXI, R/O)   SRAM (AXI)   AXI-to-APB
                                                                        |
                                                                        v
                                                                   APB fanout
                          +-----------+---------+---------+---------+----+----+
                          |           |         |         |         |         |
                        UART        SPI       GPIO      PS/2      VGA     PSRAM/SDRAM
                                     |
                              controller + declared XIP window
```

CPU 只作为主设备发起普通取指和数据访问。当前配置中所有外设和 SDRAM 都通过 32 位 APB 接口访问；MROM 和片上 SRAM 保持为 AXI 从设备。

互连中存在 buffer、fragmenter、user yanker 和 delay 模块，因此 RTL 周期数不应作为 NEMU/mini-soc 的功能兼容要求。兼容模型需要匹配的是地址、数据、访问副作用和错误行为，而不是精确延迟。

## 3. CPU 侧 AXI4 接口

### 3.1 信号集合

CPU 顶层提供一个 32 位 AXI4 master 和一个同规格 AXI4 slave。每个接口的 ID 宽度为 4 位。

| 通道 | 信号 |
| --- | --- |
| 写地址 AW | `valid`, `ready`, `addr[31:0]`, `id[3:0]`, `len[7:0]`, `size[2:0]`, `burst[1:0]` |
| 写数据 W | `valid`, `ready`, `data[31:0]`, `strb[3:0]`, `last` |
| 写响应 B | `valid`, `ready`, `resp[1:0]`, `id[3:0]` |
| 读地址 AR | `valid`, `ready`, `addr[31:0]`, `id[3:0]`, `len[7:0]`, `size[2:0]`, `burst[1:0]` |
| 读数据 R | `valid`, `ready`, `resp[1:0]`, `data[31:0]`, `last`, `id[3:0]` |

接口没有导出 `PROT`、`CACHE`、`LOCK`、`QOS` 或 `USER` 等可选 AXI 信号。

### 3.2 当前 CPU 实际产生的事务子集

虽然顶层端口采用通用 AXI4 形式，当前 `ysyx_25080230` 的 CoreBus-to-AXI 适配器只产生以下事务：

- 同一时刻最多一个未完成事务。
- 取指和数据共用同一个 AXI master；两者同时请求时数据访问优先。
- `ID = 0`。
- `LEN = 0`，即单 beat 事务。
- `SIZE = 2`，总线传输宽度固定为 4 字节。
- `BURST = INCR`。
- 地址按 32 位字对齐；字节和半字写通过 `WSTRB[3:0]` 及对应数据 lane 表示。
- 非 `OKAY` 的 `RRESP/BRESP` 被作为 CoreBus 错误返回。

这意味着 NEMU 的地址空间实现至少必须正确支持 32 位读，以及由 4 位写掩码表达的 8/16/32 位写。若以后替换 CPU，仍应以完整 AXI4 顶层端口为上限，不能把上述子集当成永久 SoC 约束。

### 3.3 当前未使用的接口

- AXI slave 端口原本用于 ChipLink/DMA 访问 CPU 一侧存储；当前 ChipLink 关闭，CPU RTL 也将所有 slave 响应输出固定为无效。
- `io_interrupt` 在 CPU 内没有实现投递，SoC 侧也固定为低。

## 4. 外设侧 APB 接口

所有 APB 从设备使用同一套 32 位接口：

| 信号 | 方向（相对外设） | 含义 |
| --- | --- | --- |
| `paddr[31:0]` | 输入 | 字节地址，外设收到的是完整系统地址 |
| `psel` | 输入 | 从设备选择 |
| `penable` | 输入 | APB access phase |
| `pprot[2:0]` | 输入 | APB 保护属性 |
| `pwrite` | 输入 | 1 为写，0 为读 |
| `pwdata[31:0]` | 输入 | 写数据 |
| `pstrb[3:0]` | 输入 | 每字节写使能 |
| `pready` | 输出 | 访问完成 |
| `prdata[31:0]` | 输出 | 读数据 |
| `pslverr` | 输出 | 从设备错误 |

总线 beat 为 4 字节。NEMU 和 mini-soc 不需要复现 APB 的 setup/access 两阶段时序，但应保存 `pstrb` 所代表的按字节写语义，并复现寄存器读写副作用。

## 5. 地址空间

下表给出当前 `SoC.scala` 声明的完整地址窗口。结束地址均为包含关系。

| 起始地址 | 结束地址 | 大小 | 设备 | 总线 | 声明属性 | 当前实现状态 |
| --- | --- | ---: | --- | --- | --- | --- |
| `0x0f00_0000` | `0x0f00_1fff` | 8 KiB | 片上 SRAM | AXI4 | R/W/X | 有效的内部 RAM |
| `0x1000_0000` | `0x1000_0fff` | 4 KiB | UART16550 | APB | R/W | 有效 |
| `0x1000_1000` | `0x1000_1fff` | 4 KiB | SPI 控制器 | APB | R/W | 有效 |
| `0x1000_2000` | `0x1000_200f` | 16 B | GPIO | APB | R/W/X | 地址已声明，RTL 为空壳 |
| `0x1001_1000` | `0x1001_1007` | 8 B | PS/2 键盘 | APB | R/W/X | 地址已声明，RTL 为空壳 |
| `0x2000_0000` | `0x2000_0fff` | 4 KiB | MROM | AXI4 | R/X | 总线有效；DPI 数据源当前返回 0 |
| `0x2100_0000` | `0x211f_ffff` | 2 MiB | VGA | APB | R/W/X | 地址已声明，RTL 为空壳 |
| `0x3000_0000` | `0x3fff_ffff` | 256 MiB | SPI Flash/XIP 窗口 | APB | R/W/X | 地址已声明；当前默认构建未启用自动 XIP 快速路径，见 7.2 |
| `0x8000_0000` | `0x803f_ffff` | 4 MiB | PSRAM | APB | R/W/X | 控制器存在；随附物理模型不存储数据 |
| `0xa000_0000` | `0xa1ff_ffff` | 32 MiB | SDRAM | APB | R/W/X | 控制器存在；随附物理模型不存储数据 |

注意：Diplomacy 节点中的 `executable` 属性是互连属性，不等价于设备内容真的可执行。例如 GPIO、键盘和 VGA 被标成 executable，但它们不是程序存储器。

当前代码没有声明 CLINT、mtime/RTC、PLIC、virtio、键盘 MMIO 寄存器规范或 NEMU 常见的串口简化端口。未命中地址窗口的访问结果也没有形成一个可供软件依赖的稳定平台契约；兼容实现应把它作为总线错误处理，不应静默映射到普通内存。

## 6. 存储接口

### 6.1 片上 SRAM

- 地址：`0x0f00_0000`，大小 8 KiB。
- 32 位 AXI4 RAM，可读、可写、可执行。
- 位于 SoC 内部，没有物理引脚或 DPI 接口。
- NEMU/mini-soc 可以直接用清零的 8 KiB 字节数组实现，并按写掩码更新。

RTL 未在接口层承诺上电初值；“清零”适合作为确定性仿真约定，但若希望严格区分硬件语义，应在测试契约中显式写出这一约定。

### 6.2 MROM

- 地址：`0x2000_0000`，大小 4 KiB。
- 只读、可执行；支持 1 至 4 字节的 AXI 读传输。
- 写地址/写数据请求不被接受，并会触发 RTL assertion。
- 数据通过 DPI-C `mrom_read(int raddr, int *rdata)` 获取。
- `raddr` 是完整系统地址，不是相对 MROM 起始地址。

当前 runner 只提供弱占位实现，所有 MROM 读取返回 0。若以后为 MROM 增加镜像，建议在宿主模型内部使用 `raddr - 0x2000_0000` 得到文件偏移，同时保留 DPI 的绝对地址接口。

### 6.3 PSRAM

- 地址：`0x8000_0000`，大小 4 MiB。
- 软件侧表现为普通的可读写、可执行 APB 存储窗口。
- 控制器物理接口：
  - `sck`：输出时钟；
  - `ce_n`：低有效片选；
  - `dio[3:0]`：双向 QSPI 数据。

随仓库提供的 `psram.v` 仅将 `dio` 置为高阻态，没有实际存储。因此“控制器存在”和“当前仿真能够保存数据”必须分开理解。NEMU/mini-soc 若要作为功能参考模型，应将该窗口实现为 4 MiB 可读写存储；后续再用测试核对真实 QSPI 控制器行为。

### 6.4 SDRAM

- 地址：`0xa000_0000`，大小 32 MiB。
- 当前配置下软件访问经 AXI-to-APB 桥进入 SDRAM 控制器。
- 另有 AXI SDRAM 控制器接口，但只有将 `sdramUseAXI` 改为 true 才会使用；它不是当前 runner 的平台配置。
- 物理接口：
  - `clk`, `cke`, `cs`, `ras`, `cas`, `we`；
  - 行/列地址 `a[12:0]`；
  - bank 地址 `ba[1:0]`；
  - 数据掩码 `dqm[1:0]`；
  - 双向数据 `dq[15:0]`。

随仓库提供的 `sdram.v` 只把 `dq` 置为高阻态，不保存数据。功能参考模型可先将这 32 MiB 视作普通可读写内存，但这只是面向软件的抽象，不代表复现了 SDRAM 初始化、刷新或访问延迟。

## 7. 外设接口

### 7.1 UART16550

UART 基地址为 `0x1000_0000`。控制器只解码地址低 3 位，因此 4 KiB 窗口内寄存器每 8 字节发生一次镜像。

| 偏移 | DLAB=0 | DLAB=1 |
| ---: | --- | --- |
| `0x0` | RBR（读）/ THR（写） | DLL |
| `0x1` | IER | DLM |
| `0x2` | IIR（读）/ FCR（写） | 同左 |
| `0x3` | LCR | LCR |
| `0x4` | MCR | MCR |
| `0x5` | LSR | LSR |
| `0x6` | MSR | MSR |
| `0x7` | SCR | SCR |

接口细节：

- 寄存器数据宽度为 8 位。
- 小端配置下，写入字节由地址低 2 位选择 `PWDATA` 中对应的 byte lane。
- 读取时，同一个 8 位寄存器值复制到 `PRDATA` 的四个 byte lane。
- `pready = psel && penable`，`pslverr = 0`。
- 物理引脚为 `uart_rx` 输入和 `uart_tx` 输出；调制解调器引脚未导出。
- UART 内部中断信号没有连接到 CPU，所以软件只能轮询。

NEMU/mini-soc 若只需要最小可启动兼容，可先实现 THR 输出、LSR 的发送空闲位和 RBR 输入；但寄存器偏移、DLAB 复用和 8 位 lane 语义应从一开始保持一致。

### 7.2 SPI 控制器与 Flash

SPI 控制器基地址为 `0x1000_1000`，寄存器按 `paddr[4:2]` 解码：

| 偏移 | 寄存器 | 说明 |
| ---: | --- | --- |
| `0x00` | TX0/RX0 | 发送/接收数据 0 |
| `0x04` | TX1/RX1 | 发送/接收数据 1 |
| `0x08` | TX2/RX2 | 发送/接收数据 2 |
| `0x0c` | TX3/RX3 | 发送/接收数据 3 |
| `0x10` | CTRL | 控制和状态 |
| `0x14` | DIVIDER | 16 位时钟分频值 |
| `0x18` | SS | 8 位从设备选择 |

`CTRL` 位定义：

| 位 | 名称 |
| ---: | --- |
| 13 | `ASS`，自动从设备选择 |
| 12 | `IE`，中断使能 |
| 11 | `LSB`，最低位先传输 |
| 10 | `TX_NEGEDGE` |
| 9 | `RX_NEGEDGE` |
| 8 | `GO` |
| 7 | 保留 |
| 6:0 | `CHAR_LEN` |

物理 SPI 接口为 `sck`、`mosi`、`miso` 和 `ss[7:0]`。`ysyxSoCFull` 内部连接如下：

- `ss[0]` 连接 Flash，片选低有效。
- `ss[7]` 连接 bitrev 占位从设备。
- Flash 与 bitrev 的 `miso` 以逻辑与合并；未选中时从设备返回 1。
- SPI 控制器中断没有接到 CPU。

Flash 物理模型只接受标准 SPI `0x03` read 命令，随后接收 24 位字节地址。它通过以下 DPI 获取数据：

```c
void flash_read(int addr, int *data);
```

其中 `addr` 是零扩展后的 24 位 Flash 字节偏移，不是 `0x3000_0000` 开始的系统绝对地址；`data` 返回从该偏移开始的连续 4 个字节组成的小端 32 位字。串行 Flash RTL 会在输出 bit 流前进行字节排列。

Flash 物理协议只有 24 位地址，因此最多直接表示 16 MiB；SoC 却声明了 256 MiB XIP 窗口。窗口高位在物理 Flash 接口中没有对应地址位，软件和兼容模型不能假定它代表 256 MiB 独立存储。

#### 当前 XIP 状态

`spi_top_apb.v` 中存在一个由 `FAST_FLASH` 宏控制的自动 XIP 快速路径，但该宏在当前源码中被注释，根 Makefile 也没有定义它。因此当前默认 runner 构建采用普通 SPI 控制器分支：外设仅使用 `paddr[4:0]` 解码寄存器，`0x3000_0000` 至 `0x3fff_ffff` 的访问会按低地址位落到 SPI 寄存器，而不会自动发起 `0x03` Flash 读取。

这与 CPU 的 `0x3000_0000` 复位入口存在直接冲突，也是后续完善 ysyx-soc 前必须解决的接口缺口。修改 NEMU/mini-soc 时建议明确区分两种测试模式：

1. **预期平台模式**：将 `0x3000_0000` 实现为从镜像文件读取的 XIP Flash，以验证软件和 CPU。
2. **当前 RTL 精确模式**：保留 SPI 低 5 位寄存器镜像行为，用于暴露并验证 ysyxSoC 的 XIP 缺口。

不要在未注明模式的情况下把这两种行为混在同一套测试预期中。

### 7.3 GPIO

- 地址窗口：`0x1000_2000` 至 `0x1000_200f`。
- 物理接口：`gpio_out[15:0]`、`gpio_in[15:0]`，以及 8 组 `gpio_seg_N[7:0]` 数码管输出。
- 当前 `gpio_top_apb.v` 只有端口声明，没有 APB 完成响应、寄存器或输出逻辑。

因此目前只能把地址窗口和引脚宽度视作接口契约，不能从当前 RTL 推导寄存器布局。NEMU/mini-soc 在寄存器定义确定前不应自创一个并宣称与 ysyxSoC 完全兼容的 GPIO ABI。

### 7.4 PS/2 键盘

- 地址窗口：`0x1001_1000` 至 `0x1001_1007`。
- 物理输入：`ps2_clk`、`ps2_data`。
- 当前 `ps2_top_apb.v` 只有端口声明，没有寄存器或协议接收逻辑。

地址和引脚已经确定，软件可见寄存器行为尚未定义。

### 7.5 VGA

- 地址窗口：`0x2100_0000` 至 `0x211f_ffff`，共 2 MiB。
- 输出：`vga_r/g/b[7:0]`、`vga_hsync`、`vga_vsync`、`vga_valid`。
- 当前 `vga_top_apb.v` 只有端口声明，不能据此断定窗口是线性 framebuffer，也没有可依赖的分辨率、像素格式或同步时序。

若 NEMU/mini-soc 先实现 framebuffer，必须将像素格式等作为暂定的软件契约单独记录，而不能归因于当前 ysyxSoC 接口。

## 8. 顶层引脚与 runner 可见性

`ysyxSoCFull` 对外导出以下引脚：

- GPIO：16 位输入、16 位输出、8 组 8 位数码管输出；
- PS/2：时钟和数据输入；
- VGA：24 位 RGB 及同步/有效输出；
- UART：RX 输入、TX 输出。

Flash SPI、PSRAM QSPI 和 SDRAM 物理模型直接实例化在 `ysyxSoCFull` 内部，不属于 `externalPins`。

runner 当前实例化的是更外层的 `ysyxSoCTop`。这个顶层只导出 `clock` 和 `reset`，并将 `ysyxSoCFull.externalPins` 接为 `DontCare`。所以当前 C++ runner：

- 不能通过顶层端口驱动 UART RX 或 PS/2/GPIO 输入；
- 不能直接读取 UART TX、VGA 或 GPIO 输出；
- 只能通过 Verilator 层次化公开信号或修改顶层导出方式观察这些引脚。

这不改变设备的内部 MMIO 地址，但会限制宿主设备接入和端到端测试能力。

## 9. NEMU/mini-soc 兼容实现建议

建议把兼容工作拆成“平台契约”和“物理精确仿真”两层。第一层优先保证软件可运行，第二层再用于比对控制器时序。

### 9.1 第一层：功能平台契约

最低限度应统一：

1. 复位 PC 为 `0x3000_0000`。
2. 使用上表中的完整地址窗口，不能沿用 NEMU 默认 PMEM 地址后假装兼容。
3. Flash 镜像以系统地址 `0x3000_0000 + file_offset` 可见；宿主 `flash_read` 收到的是 24 位相对偏移。
4. SRAM、PSRAM、SDRAM 分别是 8 KiB、4 MiB、32 MiB 的独立存储区。
5. 所有 CPU 可见数据按 RV32 小端解释，并正确处理 4 位写掩码。
6. UART 使用 16550 的 8 字节寄存器布局，而不是单寄存器 putchar 模型。
7. 当前没有可投递的设备中断、CLINT 或 RTC，测试程序使用轮询。
8. 未映射访问返回访问错误或停止仿真，避免把地址映射错误掩盖成零值读取。

### 9.2 第二层：控制器/物理接口比对

等功能测试稳定后再逐步增加：

- SPI 寄存器传输与 `0x03` Flash 串行读取；
- PSRAM QSPI 命令和 lane 时序；
- SDRAM 初始化、刷新、bank/row/column 行为；
- UART 串行波特率和 RX/TX 引脚链路；
- GPIO、PS/2、VGA 尚待定义的寄存器 ABI；
- 中断路由和宿主外设输入。

### 9.3 建议的跨模型测试点

| 测试 | 期望 |
| --- | --- |
| Reset | 第一条取指地址为 `0x3000_0000` |
| Flash image | 文件偏移 0、1、2、3 对应 Flash 起始地址的四个小端字节 |
| SRAM boundary | 首尾字可读写，窗口外访问不落入 SRAM |
| Write strobe | 对同一 32 位字分别执行 byte/halfword store，未选 byte 保持不变 |
| MROM write | 明确报错，不修改数据 |
| UART THR | 写 `0x1000_0000` 的目标 byte lane 产生一个发送字符 |
| UART mirror | `base + 8n + reg` 与 `base + reg` 访问同一寄存器 |
| SPI registers | 0x00 至 0x18 的寄存器偏移和 CTRL 位一致 |
| Interrupt | 当前平台不产生 CPU 外部中断 |
| Unmapped | 产生访问错误，不能静默作为 RAM |

## 10. 已知未决接口

在把平台称为“完整兼容”之前，需要明确以下事项：

- 选择启用 `FAST_FLASH`、实现真实 XIP 控制器，还是调整复位入口；当前三者并不一致。
- 256 MiB XIP 窗口与 24 位/16 MiB 物理 Flash 地址之间的高地址行为。
- MROM 的真实内容和加载方式。
- SRAM、PSRAM、SDRAM 的复位/上电初值。
- GPIO、PS/2、VGA 的软件可见寄存器定义。
- 未映射访问以及空壳 APB 外设的标准错误响应。
- UART/SPI 以及未来定时器的中断号和路由。
- runner 如何导出或截获 UART、键盘、GPIO 和 VGA 引脚。

## 11. 主要源码依据

- SoC 拓扑、地址窗口与当前配置：`ysyxSoC/src/SoC.scala`、`ysyxSoC/src/Top.scala`
- CPU AXI 顶层规范：`ysyxSoC/spec/cpu-interface.md`
- 当前 CPU 复位入口和 AXI 接入：`rtl/ysyx_25080230.v`
- 当前 CPU 实际 AXI 事务子集：`rtl/ysyx_25080230_corebus_axi4.sv`
- 各外设 Diplomacy/APB 边界：`ysyxSoC/src/device/*.scala`
- UART 寄存器与 APB 包装：`ysyxSoC/perip/uart16550/rtl/`
- SPI 寄存器、XIP 开关与 Flash 协议：`ysyxSoC/perip/spi/rtl/`、`ysyxSoC/perip/flash/flash.v`
- 当前物理模型和空壳外设：`ysyxSoC/perip/{psram,sdram,gpio,ps2,vga}/`
- runner 的 Flash/MROM DPI：`src/dpi_fallback.cpp`

本文以当前分支代码为准。若后续修改地址、配置宏或外设 RTL，应同步更新本文并在 NEMU、mini-soc 和 ysyx-soc 三端运行同一组地址空间契约测试。
