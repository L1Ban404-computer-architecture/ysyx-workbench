# 设置 Slang 的默认仿真时间单位，并收集 RTL 与测试台源码。
--timescale 1ns/1ps

# 递归匹配设计和测试台的 SystemVerilog 文件，供编辑器建立交叉引用。
rtl/.../*.sv
iverilog/.../*.sv
