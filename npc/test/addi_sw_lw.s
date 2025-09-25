    .section .text
    .globl   _start
_start:
# 1. 初始化寄存器
    addi     x1, x0, 16     # x1 = 16 (作为内存基地址偏移)
    addi     x2, x0, 0x1234 # x2 = 0x1234 (要存入内存的数据)

# 2. 写入数据到内存
    sw       x2, 0(x1)      # memory[16] = 0x1234

# 3. 用 jalr 设置新的 PC，同时保存返回地址
    addi     x3, x0, 8      # x3 = 8 (偏移量)
    jalr     x4, x3(x1)     # 跳转到 (x1+x3)=24，同时 x4=PC+4

# 4. 在目标处执行 lw
target:
    lw       x5, -8(x1)     # x5 = memory[16]，应该取回 0x1234

# 死循环防止跑飞
end:
    jal      x0, 0
