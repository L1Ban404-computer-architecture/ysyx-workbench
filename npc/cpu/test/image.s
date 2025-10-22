    .section .text
    .globl   _start

_start:
# ========== 初始化寄存器 ==========
    lui      x1, 0x10000        # x1 = 0x10000000 (基址)
    addi     x2, x0, 42         # x2 = 42
    addi     x3, x0, 7          # x3 = 7

# ========== 算术测试 ==========
    add      x4, x2, x3         # x4 = 42 + 7 = 49

# ========== 存储测试 (SW) ==========
    sw       x4, 0(x1)          # MEM[0x10000000] = 49

# ========== 载入测试 (LW) ==========
    lw       x5, 0(x1)          # x5 = MEM[0x10000000] = 49

# ========== 字节存取测试 ==========
    addi     x6, x0, 0xAB       # x6 = 0xAB
    sb       x6, 4(x1)          # MEM[0x10000004] = 0xAB
    lbu      x7, 4(x1)          # x7 = 0x000000AB

# ========== 调用子函数 (JALR) ==========
    addi     x10, x0, 5         # 参数 a0 = 5
    addi     x11, x0, 6         # 参数 a1 = 6
    addi     x12, x0, ret_label # x12 = 返回地址
    jalr     x12, 0(x0)         # 跳转到x0+0 => 其实没跳，示范jalr结构

ret_label:
# 实际使用 jalr 调用子程序
    la       x12, add_func      # x12 = 子程序地址
    jalr     x1, 0(x12)         # 保存返回地址到x1，跳转 add_func

after_call:
# ========== 程序结束 ==========
    ebreak                      # 模拟退出程序


# ========== 子程序: add_func(a0 + a1) ==========
# 参数：x10 = a0, x11 = a1
# 返回：x10 = a0 + a1
add_func:
    add      x10, x10, x11      # a0 = a0 + a1
    jalr     x0, 0(x1)          # 返回 (跳转到x1)
