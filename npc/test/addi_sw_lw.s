    .section .text
    .align   2            # 对齐到 4 字节边界（指令边界）

_start:
# x1 ← 16
    addi     x1, x0, 16

# x2 ← 0
    addi     x2, x0, 0

# 使用 x1 作为基址，向 memory[16+0] 存储 0x12345678
    addi     x3, x0, 0x78 # 低 8 位
    sw       x3, 0(x1)    # 存入内存地址 16

# 从内存地址 16 取回数据到 x4
    lw       x4, 0(x1)

# 通过 jalr 跳转到 label done
    la       x5, done     # 取 label 地址到 x5
    jalr     x0, x5, 0    # 无返回地址 (rd = x0)

done:
# 无限循环防止退出
    addi     x0, x0, 0
    jal      x0, 0        # halt
