    .section .text
    .globl   _start

_start:
# x1 = 0x10
    addi     x1, x0, 16

# x3 = 0x78 (写入的数据)
    addi     x3, x0, 0x78

# [0x10] = 0x00000078
    sw       x3, 0(x1)

# x4 = [0x10]
    lw       x4, 0(x1)

# 跳转到 done
    la       x5, done
    jalr     x0, x5, 0

done:
# 死循环
    addi     x0, x0, 0
    jal      x0, 0
