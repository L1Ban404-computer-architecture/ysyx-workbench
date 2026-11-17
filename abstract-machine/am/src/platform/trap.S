#define concat_temp(x, y) x ## y
#define concat(x, y) concat_temp(x, y)
#define MAP(c, f) c(f)

/* 同一份入口同时支持 RV32/RV32E，寄存器数量由编译器预定义决定。 */
#if __riscv_xlen == 32
#define LOAD  lw
#define STORE sw
#define XLEN  4
#else
#define LOAD  ld
#define STORE sd
#define XLEN  8
#endif

#define REGS_LO16(f) \
      f( 1)       f( 3) f( 4) f( 5) f( 6) f( 7) f( 8) f( 9) \
f(10) f(11) f(12) f(13) f(14) f(15)
#ifndef __riscv_e
#define REGS_HI16(f) \
                                    f(16) f(17) f(18) f(19) \
f(20) f(21) f(22) f(23) f(24) f(25) f(26) f(27) f(28) f(29) \
f(30) f(31)
#define NR_REGS 32
#else
#define REGS_HI16(f)
#define NR_REGS 16
#endif

#define REGS(f) REGS_LO16(f) REGS_HI16(f)

/* x0 不需要保存；x2(sp) 通过释放整个异常帧恢复，因此不参与逐寄存器 PUSH/POP。 */
#define PUSH(n) STORE concat(x, n), (n * XLEN)(sp);
#define POP(n)  LOAD  concat(x, n), (n * XLEN)(sp);

/* 向上取整到 16 字节，保证调用 C 处理函数时栈仍符合 ABI。 */
#define CONTEXT_SIZE  (((NR_REGS + 4) * XLEN + 15) & -16)
#define OFFSET_SP     ( 2 * XLEN)
#define OFFSET_CAUSE  ((NR_REGS + 0) * XLEN)
#define OFFSET_STATUS ((NR_REGS + 1) * XLEN)
#define OFFSET_EPC    ((NR_REGS + 2) * XLEN)
#define OFFSET_TVAL   ((NR_REGS + 3) * XLEN)

.align 3
.globl __am_asm_trap
__am_asm_trap:
  /* 先建立完整异常帧，再读取会被 C 函数改写的临时寄存器。 */
  addi sp, sp, -CONTEXT_SIZE

  MAP(REGS, PUSH)

  csrr t0, mcause
  STORE t0, OFFSET_CAUSE(sp)
  csrr t0, mstatus
  STORE t0, OFFSET_STATUS(sp)
  csrr t0, mepc
  STORE t0, OFFSET_EPC(sp)
  csrr t0, mtval
  STORE t0, OFFSET_TVAL(sp)

  /* C 层可以返回另一个 Context，从而完成内核上下文切换。 */
  mv a0, sp
  call __am_irq_handle
  mv sp, a0

  LOAD t1, OFFSET_STATUS(sp)
  LOAD t2, OFFSET_EPC(sp)
  csrw mstatus, t1
  csrw mepc, t2

  MAP(REGS, POP)

  /* x2 在此恢复为进入异常前的值。 */
  addi sp, sp, CONTEXT_SIZE
  mret
