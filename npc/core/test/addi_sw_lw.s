    .section .text
    .globl   _start
_start:
# 2. 准备要写入的立即数
    lui      x6, 0x12345   # x6 = 0x12345_000 (高20位)
    addi     x6, x6, 0x678 # x6 = 0x12345678 (附加低12位)

# 3. 将 x6 的值存到内存[x5 + 0]
    sw       x6, 0x100(x0)

# 4. 程序结束，触发 ebreak
    ebreak
