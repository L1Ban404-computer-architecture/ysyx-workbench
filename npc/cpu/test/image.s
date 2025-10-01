    .section .text
    .globl   _start
_start:
# 设置寄存器 x1 = 0x12345678（举例）
    lui      x1, 0x12345   # x1 = 0x12345000
    addi     x1, x1, 0x678 # x1 = 0x12345678

# 设置寄存器 x2 = 0x80001000（目标内存地址）
    lui      x2, 0x80001
    addi     x2, x2, 0x0

# 测试 sb 指令
# 将 x1 的低 8 位存储到 x2 内存地址
    sw       x1, 0(x2)

# 再做一次测试，把 x1 的低 8 位存储到 x2+1
    lbu      x3, 2(x2)
    sw       x3, 4(x2)
# 用 ebreak 退出
    ebreak