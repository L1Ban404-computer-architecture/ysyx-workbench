#ifndef ARCH_H__
#define ARCH_H__

#include <stdint.h>

#ifdef __riscv_e
#define NR_REGS 16
#else
#define NR_REGS 32
#endif

struct Context {
  // trap.S 按物理寄存器编号预留保存区，随后保存 trap 相关 CSR 快照。
  // x0 无需保存，x2(sp) 由异常帧基址恢复；pdir 与寄存器区重叠以保持 AM ABI。
  union {
    void *pdir;
    uintptr_t gpr[NR_REGS];
  };
  uintptr_t mcause;
  uintptr_t mstatus;
  uintptr_t mepc;
  uintptr_t mtval;
} __attribute__((aligned(16)));

#ifdef __riscv_e
#define GPR1 gpr[15] // a5
#else
#define GPR1 gpr[17] // a7
#endif

#define GPR2 gpr[0]
#define GPR3 gpr[0]
#define GPR4 gpr[0]
#define GPRx gpr[0]

#endif
