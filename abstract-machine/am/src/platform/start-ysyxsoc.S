.section entry, "ax"
.globl _start
.type _start, @function

# runner 从 Flash 复位向量直接进入此处，此时不能依赖已初始化的 RAM 数据。
_start:
  mv s0, zero
  # norelax 防止汇编器把 gp 初始化松弛为依赖旧 gp 值的指令。
  .option push
  .option norelax
  la gp, __global_pointer$
  .option pop
  # 栈位于 SRAM 顶部，链接脚本保证其满足 ABI 对齐要求。
  la sp, _stack_pointer
  call __am_bootloader_stage1
  call _trm_init

.size _start, . - _start
