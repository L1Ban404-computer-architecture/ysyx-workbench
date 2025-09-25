    .section .text
    .align   2            # 对齐到 4 字节边界（指令边界）
# 下面是示例指令（addi / sw / lw）
    addi     a0,zero,20
    jalr     ra,16(zero)  # 10 <fun>
    jalr     ra,12(zero)  # c <halt>

    jal      x0, 0        # halt

    addi     a0,a0,10
    sw       a0,256(zero)
    jalr     zero,0(ra)
