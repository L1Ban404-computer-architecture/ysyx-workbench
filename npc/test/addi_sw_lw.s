    .section .text
    .align   2           # 对齐到 4 字节边界（指令边界）
# 下面是示例指令（addi / sw / lw）
    addi     x1, x0, 114 # x1 = 114
    addi     x2, x0, 514 # x2 = 514
    addi     x3, x1, 2   # x3 = 116
    sw       x2, 0(x3)   # mem[x3] = x2 = 514
    lw       x4, 0(x3)   # x4 = mem[x3] = 514
    addi     x5, x4, -2  # x5 = x4 - 2 = 512
    sw       x3, 0(x5)   # mem[x5] = x3 = 116
    jal      x0, 0       # halt
