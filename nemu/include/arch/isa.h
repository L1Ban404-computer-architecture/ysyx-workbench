#ifndef NEMU_ARCH_ISA_H
#define NEMU_ARCH_ISA_H

#define NEMU_ISA_ID_riscv32e 1
#define NEMU_ISA_ID_riscv32 2

#if ISA == NEMU_ISA_ID_riscv32e
#include "riscv32e.h"
#elif ISA == NEMU_ISA_ID_riscv32
#include "riscv32.h"
#else
#error "ISA must be riscv32e or riscv32"
#endif

#endif
