#ifndef NEMU_ISA_H
#define NEMU_ISA_H

#include "isa-def.h"

struct Decode;
struct AddressSpace;

void isa_reset(CPU_state *cpu, vaddr_t reset_vector);
void isa_exec_once(CPU_state *cpu, struct AddressSpace *space, struct Decode *s);

#endif
