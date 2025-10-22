    .section .text
    .globl   _start

_start:
    lui      x1, 0x80001  # x1 = 0x10000000 (基址)
    addi     x2, x0, 42   # x2 = 42
    addi     x3, x0, 7    # x3 = 7
    add      x4, x2, x3   # x4 = 42 + 7 = 49
    sw       x4, 0(x1)    # MEM[0x10000000] = 49
    lw       x5, 0(x1)    # x5 = MEM[0x10000000] = 49
    addi     x6, x0, 0xff # x6 = 255
    sb       x6, 5(x1)    # MEM[0x10000004] = 255 (字节存储)
    lbu      x7, 5(x1)    # x7 = MEM[0x10000004] = 255 (无符号字节加载)
    lui      x8, 0x80000  # x8 = 0x12345000
    jalr     x1, 48(x8)   # 跳转到地址 0x12345000 (模拟调用)
    lui      a0, 0
    addi     a0,x0,-1
    ebreak                # 模拟退出程序
