# 四值与网表仿真

从工作区运行 `make -C npc sim-iverilog IMG=/absolute/program.bin`。
网表使用 `sim-iverilog-netlist`，额外传入 `NETLIST` 与 `CELLS`。
两条路径共用 `tb.sv`、`axi_memory.sv`，只切换 DUT 源文件。

提交核从 0x30000000 复位；测试平台 Boot ROM 跳至 RAM 中的 0x80000000。
128 MiB RAM 直接从 bin 初始化，未写入内容保留 X。
支持 AXI 突发读与独立 AW/W 握手。UART 提供发送功能，CLINT 使用核内实现。

AM 向 RAM 最后一个字写入完整退出码：零为 PASS，非零、X/Z、非法请求或超时为失败。
不识别预取到的 ebreak，也不匹配异常栈或依赖网表内部名称。
`MAX_CYCLES` 默认为一亿拍；`WAVE` 可指定可选波形文件。
