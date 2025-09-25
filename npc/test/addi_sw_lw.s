    .section .text
    .globl   _start
_start:
    addi     x2, x0, 0x100 # x2 = 0, 作为基址

# 写入数据 memory[0x20] = 5, memory[0x24] = 7
    addi     x3, x0, 5
    sw       x3, 0x20(x2)

    addi     x4, x0, 7
    sw       x4, 0x24(x2)

# PC 相对调用 func
    jal      x1, func      # 保存返回地址到 x1

# 函数返回后，程序结束：自陷死循环
loop:
    jal      x0, 0x18


#-----------------------------------
# 子函数: 从0x20和0x24取数相加，写回0x40
func:
    lw       x6, 0x20(x2)
    lw       x7, 0x24(x2)
    addi     x6, x6, 7     # 直接加 7（因为x7=7）
    sw       x6, 0x40(x2)

# 返回
    jalr     x0, x1, 0
