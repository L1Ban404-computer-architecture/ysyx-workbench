# 路径相对于 npc 工作区根目录。缺省时间单位与 Icarus 测试台一致。
--timescale 1ns/1ps

# 递归查找编译单元。头文件由 `include 加载，综合专用的 .v 映射单独使用。
riscv-core/rtl/.../*.sv
riscv-core/iverilog/.../*.sv
