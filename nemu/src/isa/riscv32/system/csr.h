#ifndef NEMU_RISCV32_CSR_H
#define NEMU_RISCV32_CSR_H

#include "isa-def.h"

bool csr_read(const CPU_state *cpu, uint32_t csr, word_t *value);
bool csr_write(CPU_state *cpu, uint32_t csr, word_t value);
vaddr_t isa_raise_trap(CPU_state *cpu, word_t cause, vaddr_t epc);
vaddr_t isa_mret(CPU_state *cpu);

#endif
