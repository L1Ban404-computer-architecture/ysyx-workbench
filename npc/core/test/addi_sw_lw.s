    .section .text
    .globl   _start
_start:
# 初始化寄存器
    addi     x1, x0, 10    # x1 = 10
    addi     x2, x0, 20    # x2 = 20
    addi     sp, x0, 0x100 # 设置sp = 0x100 (简化)

# 调用子程序，计算 x1 + x2，并返回
    sw       x1 , 0(sp)    # 保存 x1 到内存
    sw       x2 , 4(sp)    # 保存 x2 到内存
    jal      x3, add_func  # 跳转到 add_func，x3保存返回地址

# 将结果存入内存[sp]

    sw       x5, 8(sp)     # 保存结果到内存

# 程序结束
    ebreak

# 子程序：x1 + x2 -> x5
add_func:
    lw       x4, 0(sp)     # 从内存加载 x1
    lw       x5, 4(sp)     # 从内存加载 x2
    add      x5, x4, x5    # x5 = x1 + x2
    jalr     x0, 0(x3)     # 返回调用点
