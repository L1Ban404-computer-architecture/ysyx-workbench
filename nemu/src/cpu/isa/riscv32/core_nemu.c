/***************************************************************************************
 * Copyright (c) 2014-2024 Zihao Yu, Nanjing University
 *
 * NEMU is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan
 *PSL v2. You may obtain a copy of Mulan PSL v2 at:
 *          http://license.coscl.org.cn/MulanPSL2
 *
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY
 *KIND, EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO
 *NON-INFRINGEMENT, MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 *
 * See the Mulan PSL v2 for more details.
 ***************************************************************************************/

#include "isa.h"
#include "macro.h"
#include <cpu/cpu.h>
#include <cpu/decode.h>
#include <cpu/ifetch.h>
#include <stdbool.h>
#include <utils.h>

CPU_state cpu = {};
bool call_flag, ret_flag, exc_flag, mret_flag;
void difftest_skip_ref();
static inline int check_gpr_idx(int idx) {
  IFDEF(CONFIG_RT_CHECK, assert(idx >= 0 && idx < MUXDEF(CONFIG_RVE, 16, 32)));
  return idx;
}
static inline int check_csr_idx(int idx) {
  extern const int csr_num[];
  for (int i = 0; i < NR_CSR; i++)
    if (csr_num[i] == idx)
      return i;
  panic("Unhandled CSR index: 0x%x", idx);
}
#define gpr(idx) (cpu.gpr[check_gpr_idx(idx)])
#define csr(idx) (cpu.csr[check_csr_idx(idx)])
#define GPR(i) gpr(i)
#define CSR(i) csr(i)
#define Mr vaddr_read
#define Mw vaddr_write

enum {
  TYPE_I,
  TYPE_U,
  TYPE_S,
  TYPE_J,
  TYPE_R,
  TYPE_B,
  TYPE_N, // none
};
#define src1R()                                                                \
  do {                                                                         \
    *src1 = GPR(rs1);                                                          \
  } while (0)
#define src2R()                                                                \
  do {                                                                         \
    *src2 = GPR(rs2);                                                          \
  } while (0)
#define immI()                                                                 \
  do {                                                                         \
    *imm = SEXT(BITS(i, 31, 20), 12);                                          \
  } while (0)
#define immU()                                                                 \
  do {                                                                         \
    *imm = SEXT(BITS(i, 31, 12), 20) << 12;                                    \
  } while (0)
#define immS()                                                                 \
  do {                                                                         \
    *imm = (SEXT(BITS(i, 31, 25), 7) << 5) | BITS(i, 11, 7);                   \
  } while (0)
#define immJ()                                                                 \
  do {                                                                         \
    *imm = (SEXT(BITS(i, 31, 31), 1) << 20) | (BITS(i, 19, 12) << 12) |        \
           (BITS(i, 20, 20) << 11) | (BITS(i, 30, 21) << 1);                   \
  } while (0)
#define immB()                                                                 \
  do {                                                                         \
    *imm = (SEXT(BITS(i, 31, 31), 1) << 12) | (BITS(i, 7, 7) << 11) |          \
           (BITS(i, 30, 25) << 5) | (BITS(i, 11, 8) << 1);                     \
  } while (0)

static void decode_operand(Decode *s, int *rd, word_t *src1, word_t *src2,
                           word_t *imm, int type) {
  uint32_t i = s->isa.inst;
  int rs1 = BITS(i, 19, 15);
  int rs2 = BITS(i, 24, 20);
  *rd = BITS(i, 11, 7);
  switch (type) {
  case TYPE_I:
    src1R();
    immI();
    break;
  case TYPE_U:
    immU();
    break;
  case TYPE_S:
    src1R();
    src2R();
    immS();
    break;
  case TYPE_J:
    immJ();
    break;
  case TYPE_R:
    src1R();
    src2R();
    break;
  case TYPE_B:
    src1R();
    src2R();
    immB();
    break;
  case TYPE_N:
    break;
  default:
    panic("unsupported type = %d", type);
  }
}

static int decode_exec(Decode *s) {
  s->dnpc = s->snpc;
  call_flag = false;
  ret_flag = false;
  exc_flag = false;
  mret_flag = false;
  cpu.csr[MCYCLEH] += (++cpu.csr[MCYCLE] == 0);
#define INSTPAT_INST(s) ((s)->isa.inst)
#define INSTPAT_MATCH(s, name, type, ... /* execute body */)                   \
  {                                                                            \
    int rd = 0;                                                                \
    word_t src1 = 0, src2 = 0, imm = 0;                                        \
    decode_operand(s, &rd, &src1, &src2, &imm, concat(TYPE_, type));           \
    __VA_ARGS__;                                                               \
  }

  INSTPAT_START();
  INSTPAT("??????? ????? ????? ??? ????? 00101 11", auipc, U,
          GPR(rd) = s->pc + imm);
  INSTPAT("??????? ????? ????? ??? ????? 01101 11", lui, U, GPR(rd) = imm);
  INSTPAT("??????? ????? ????? 000 ????? 00100 11", addi, I,
          GPR(rd) = src1 + imm);
  INSTPAT("??????? ????? ????? 100 ????? 00100 11", xori, I,
          GPR(rd) = src1 ^ imm);
  INSTPAT("0000000 ????? ????? 001 ????? 00100 11", slli, I,
          GPR(rd) = src1 << imm);
  INSTPAT("0100000 ????? ????? 101 ????? 00100 11", srai, I,
          GPR(rd) = (int32_t)src1 >> (imm & 31));
  INSTPAT("0000000 ????? ????? 101 ????? 00100 11", srli, I,
          GPR(rd) = src1 >> (imm & 31));
  INSTPAT("0100000 ????? ????? 101 ????? 01100 11", sra, R,
          GPR(rd) = (int32_t)src1 >> (src2 & 31));
  INSTPAT("0000000 ????? ????? 101 ????? 01100 11", srl, R,
          GPR(rd) = src1 >> (src2 & 31));
  INSTPAT("0000000 ????? ????? 001 ????? 01100 11", sll, R,
          GPR(rd) = src1 << (src2 & 31));
  INSTPAT("0000000 ????? ????? 000 ????? 01100 11", add, R,
          GPR(rd) = src1 + src2);
  INSTPAT("0100000 ????? ????? 000 ????? 01100 11", sub, R,
          GPR(rd) = src1 - src2);
  INSTPAT("0000000 ????? ????? 111 ????? 01100 11", and, R,
          GPR(rd) = src1 & src2);
  INSTPAT("0000000 ????? ????? 011 ????? 01100 11", sltu, R,
          GPR(rd) = src1 < src2);
  INSTPAT("0000000 ????? ????? 010 ????? 01100 11", slt, R,
          GPR(rd) = (int32_t)src1 < (int32_t)src2);
  INSTPAT("0000000 ????? ????? 100 ????? 01100 11", xor, R,
          GPR(rd) = src1 ^ src2);
  INSTPAT("0000000 ????? ????? 110 ????? 01100 11", or, R,
          GPR(rd) = src1 | src2);
  INSTPAT("??????? ????? ????? 110 ????? 00100 11", ori, I,
          GPR(rd) = src1 | imm);
  INSTPAT("0000001 ????? ????? 110 ????? 01100 11", rem, R,
          GPR(rd) = (int32_t)src1 % (int32_t)src2);
  INSTPAT("0000001 ????? ????? 111 ????? 01100 11", remu, R,
          GPR(rd) = src1 % src2);
  INSTPAT("0000001 ????? ????? 000 ????? 01100 11", mul, R,
          GPR(rd) = (int32_t)src1 * (int32_t)src2);
  INSTPAT("0000001 ????? ????? 001 ????? 01100 11", mulh, R,
          GPR(rd) = (int64_t)(int32_t)src1 * (int64_t)(int32_t)src2 >> 32);
  INSTPAT("0000001 ????? ????? 011 ????? 01100 11", mulhu, R,
          GPR(rd) = (uint64_t)src1 * (uint64_t)src2 >> 32);
  INSTPAT("0000001 ????? ????? 100 ????? 01100 11", DIV, R,
          GPR(rd) = (int32_t)src1 / (int32_t)src2);
  INSTPAT("0000001 ????? ????? 101 ????? 01100 11", DIVu, R,
          GPR(rd) = src1 / src2);
  INSTPAT("??????? ????? ????? 111 ????? 00100 11", ANDI, I,
          GPR(rd) = src1 & imm);
  INSTPAT("??????? ????? ????? 011 ????? 00100 11", SLTIU, I,
          GPR(rd) = src1 < imm);
  INSTPAT("??????? ????? ????? 010 ????? 00100 11", SLTI, I,
          GPR(rd) = (int32_t)src1 < (int32_t)imm);
  INSTPAT("??????? ????? ????? 100 ????? 00000 11", lbu, I,
          GPR(rd) = Mr(src1 + imm, 1));
  INSTPAT("??????? ????? ????? 101 ????? 00000 11", lhu, I,
          GPR(rd) = Mr(src1 + imm, 2));
  INSTPAT("??????? ????? ????? 010 ????? 00000 11", lw, I,
          GPR(rd) = Mr(src1 + imm, 4));
  INSTPAT("??????? ????? ????? 001 ????? 00000 11", lh, I,
          GPR(rd) = SEXT(Mr(src1 + imm, 2), 16));
  INSTPAT("??????? ????? ????? 000 ????? 00000 11", lb, I,
          GPR(rd) = SEXT(Mr(src1 + imm, 1), 8));
  INSTPAT("0000000 00000 00001 000 00000 11001 11", RET, I, s->dnpc = src1 & ~1;
          ret_flag = true;);
  INSTPAT("??????? ????? ????? 000 ????? 11001 11", JALR, I, GPR(rd) = s->snpc;
          s->dnpc = (src1 + imm) & ~1; if (rd == 1) call_flag = true;);
  INSTPAT("??????? ????? ????? 000 ????? 01000 11", sb, S,
          Mw(src1 + imm, 1, src2));
  INSTPAT("??????? ????? ????? 001 ????? 01000 11", sh, S,
          Mw(src1 + imm, 2, src2));
  INSTPAT("??????? ????? ????? 010 ????? 01000 11", SW, S,
          Mw(src1 + imm, 4, src2););
  INSTPAT("??????? ????? ????? ??? ????? 11011 11", JAL, J, GPR(rd) = s->snpc;
          s->dnpc = s->pc + imm; if (rd == 1) call_flag = true;);
  INSTPAT("??????? ????? ????? 000 ????? 11000 11", BEQ, B,
          s->dnpc = (src1 == src2) ? s->pc + imm : s->snpc;);
  INSTPAT("??????? ????? ????? 001 ????? 11000 11", BNE, B,
          s->dnpc = (src1 != src2) ? s->pc + imm : s->snpc;);
  INSTPAT("??????? ????? ????? 101 ????? 11000 11", BGE, B,
          s->dnpc = ((int32_t)src1 >= (int32_t)src2) ? s->pc + imm : s->snpc;);
  INSTPAT("??????? ????? ????? 111 ????? 11000 11", BGEU, B,
          s->dnpc = (src1 >= src2) ? s->pc + imm : s->snpc;);
  INSTPAT("??????? ????? ????? 100 ????? 11000 11", BLT, B,
          s->dnpc = ((int32_t)src1 < (int32_t)src2) ? s->pc + imm : s->snpc;);
  INSTPAT("??????? ????? ????? 110 ????? 11000 11", BLTU, B,
          s->dnpc = (src1 < src2) ? s->pc + imm : s->snpc;);
  INSTPAT("??????? ????? ????? 001 ????? 11100 11", csrrw, I,
          word_t tmp = CSR(imm & 0xfff);
          CSR(imm & 0xfff) = src1; GPR(rd) = tmp;
          IFDEF(CONFIG_DIFFTEST, difftest_skip_ref()););
  INSTPAT("??????? ????? ????? 010 ????? 11100 11", csrrs, I,
          word_t tmp = CSR(imm & 0xfff);
          CSR(imm & 0xfff) = tmp | src1; GPR(rd) = tmp;
          IFDEF(CONFIG_DIFFTEST, difftest_skip_ref()););
  INSTPAT("0000000 00000 00000 000 00000 11100 11", ecall, N,
          s->dnpc = isa_raise_intr(0x0000000B, s->pc);
          exc_flag = true; IFDEF(CONFIG_DIFFTEST, difftest_skip_ref()););
  INSTPAT("0011000 00010 00000 000 00000 11100 11", mret, N,
          s->dnpc = CSR(0x341);
          mret_flag = true; IFDEF(CONFIG_DIFFTEST, difftest_skip_ref()););
  INSTPAT("0000000 00001 00000 000 00000 11100 11", ebreak, N,
          NEMUTRAP(s->pc, GPR(10))); // GPR(10) is $a0
  INSTPAT("??????? ????? ????? ??? ????? ????? ??", inv, N, INV(s->pc));
  INSTPAT_END();
  Assert(s->dnpc << 30 == 0, "misaligned pc = " FMT_WORD, s->dnpc);
  GPR(0) = 0; // reset $zero to 0

  return 0;
}

int cpu_exec_once(Decode *s) {
  s->snpc = s->pc;
  s->isa.inst = inst_fetch(&s->snpc, 4);
  return decode_exec(s);
}

void close_cpu() {}