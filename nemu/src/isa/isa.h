#ifndef NEMU_ISA_H
#define NEMU_ISA_H

#include "state.h"

struct Decode;
struct AddressSpace;

// 从指定地址开始执行，初始化寄存器和机器态状态。
void isa_reset(CPU_state *cpu, vaddr_t reset_vector);

// 执行一条指令，填写下一 PC 和退休记录，由模型层提交 PC。
void isa_exec_once(CPU_state *cpu, struct AddressSpace *space,
                   struct Decode *s);

#endif
