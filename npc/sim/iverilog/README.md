# Icarus Verilog 四值仿真

使用 `build/rtl/verilog/ysyx_25080230.v` 作为 DUT，直接读取当前
AbstractMachine `ARCH=runner` 生成的裸二进制 `.bin`，无需转换为 hex。
依赖 `iverilog`、`vvp` 和兄弟目录 `riscv-runner/api/generated/rv_contract.mk`。

在 riscv-core 根目录运行：

```sh
make iverilog
make iverilog WAVE=build/tests/iverilog/wave.fst
make iverilog IMAGE=../am-kernels/tests/cpu-tests/build/dummy-runner.bin
make iverilog IMAGE=../am-kernels/kernels/hello/build/hello-runner.bin
```

默认读取 `am-kernels/rt-thread-am/bsp/abstract-machine/build/rtthread-runner.bin`，
即当前已编译的 RT-Thread 镜像；可用 `IMAGE` 指定其他镜像。

也可以进入本目录：

```sh
make run
make run MAX_CYCLES=20000000
make run WAVE=../../build/tests/iverilog/wave.fst
make run WAVE=../../build/tests/iverilog/wave.vcd
```

`IMAGE`、`WAVE` 的相对路径以执行 make 的目录为准。`MAX_CYCLES` 默认一千万拍，
时钟周期为 10 ns。高有效同步复位保持至少十个完整周期，随后在上升沿以
非阻塞赋值释放，模拟同步寄存器输出。编译产物放在 `build/tests/iverilog/`。
`make build` 只编译，`make clean` 只清理本仿真的产物。

默认不生成波形；指定 `WAVE` 后，`.fst` 后缀选择 FST dumper，其他后缀使用 VCD。
FST 由 vvp 直接生成，无需经过 VCD 转换，可以用 GTKWave 或 Surfer 打开。
RT-Thread 返回 `msh >` 后会持续等待；可以主动结束仿真，或等待周期上限报超时。

已有 DUT 文件会直接复用；文件缺失时自动调用 RTL 的 `verilog` 目标。
修改 RTL 或切换 ISA 配置后，先按当前契约重新导出，例如 RV32E：

```sh
make -C rtl verilog RVE=1
```

## Nangate45 门级仿真

在 riscv-core 根目录运行：

```sh
make -C tests/iverilog build-gate
make -C tests/iverilog run-gate
make -C tests/iverilog run-gate WAVE=../../build/tests/iverilog/gate.fst
```

`run-gate` 同样默认运行 RT-Thread，支持 `IMAGE`、`MAX_CYCLES` 和 `WAVE`。
门级可执行文件单独保存为 `build/tests/iverilog/gate.vvp`。
编译使用以下文件，路径可以通过 `GATE_NETLIST`、`GATE_CELLS` 覆盖：

- `build/rtl/verilog/synth/nangate45-1000MHz/ysyx_25080230.netlist.v.sim`
- `$(YOSYS_STA_HOME)/pdk/nangate45/sim/cells.v`，其中 `YOSYS_STA_HOME`
  默认是 `~/.local/yosys-sta`。

`.netlist.v.sim` 是综合脚本生成的仿真网表，保留现有 testbench 使用的总线端口；
同目录的 `.netlist.v` 已将端口拆成单个位，不能直接替换。
网表需要预先生成，RV32E 的生成命令为：

```sh
make -C rtl synth RVE=1 PDK=nangate45 CLK_FREQ_MHZ=1000
```

这是标准单元功能仿真，未回标 SDF；testbench 时钟周期仍为 10 ns。
同步释放的复位在下一次下降沿前稳定，使现有 `CLKGATE_X1` 模型能采样派生使能。
RTL 和门级仿真共用这套复位时序。

## 实现范围

- `tb.sv`：连接 DUT、时钟、复位、超时、可选 FST / VCD 和 AXI 控制信号 X/Z 检查。
- `axi_memory.sv`：消费 runner 地址契约，提供 Flash、SRAM、PSRAM、SDRAM，
  支持 INCR / WRAP 突发读取、单拍写入和字节写掩码。读、写各保留一笔在途事务，
  响应在背压期间保持稳定，AW 与 W 独立握手。
- UART 提供 AM 所需的 DLAB 配置、发送就绪状态和终端输出；接收状态恒为空。
  GPIO 写入被接受，读取返回零。CLINT 使用 DUT 内部实现。
  其他外设和未映射访问会报错，不模拟完整 SoC 的设备与时序。

RAM、Flash 镜像之外的内容和 DUT 未复位状态保留 X；允许未初始化寄存器被保存到
栈中，不把这些数据强制清零。非法 AXI 请求、未知控制信号和未知串口输出会报错。

## 程序退出

导出的 DUT 不包含退休调试接口。仿真通过当前 AM 的 `am/src/riscv-runner/trap.S`
保存上下文的写入序列识别退出：依次观察 x1、x3 到最后一个 GPR、`mcause`、
`mstatus`、`mepc`，确认 `mcause == 3`，并核对 `mepc` 指向 `ebreak`。
保存的 `a0 == 0` 输出 `PASS`；非零或含 X/Z 输出 `FAIL` 并以非零状态结束。
这种方式读取的是已经执行的异常保存过程，不依赖导出网表的内部信号编号。

退出检测依赖当前 AM 异常帧布局；替换 `trap.S` 或自行接管异常入口时，需要同步
调整 `observe_trap`。仅含裸 `ebreak`、没有 AM 异常入口的镜像不适用该退出检测。
不主动退出的程序运行至 `MAX_CYCLES` 后报 `TIMEOUT`。
