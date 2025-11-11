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
#include "local-include/reg.h"
#include "macro.h"
#include <cpu/cpu.h>
#include <cpu/decode.h>
#include <cpu/ifetch.h>
#include <stdbool.h>
#include <utils.h>

bool call_flag, ret_flag, exc_flag, mret_flag;
void difftest_skip_ref();
#define R(i) gpr(i)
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
    *src1 = R(rs1);                                                            \
  } while (0)
#define src2R()                                                                \
  do {                                                                         \
    *src2 = R(rs2);                                                            \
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
          R(rd) = s->pc + imm);
  INSTPAT("??????? ????? ????? ??? ????? 01101 11", lui, U, R(rd) = imm);
  INSTPAT("??????? ????? ????? 000 ????? 00100 11", addi, I,
          R(rd) = src1 + imm);
  INSTPAT("??????? ????? ????? 100 ????? 00100 11", xori, I,
          R(rd) = src1 ^ imm);
  INSTPAT("0000000 ????? ????? 001 ????? 00100 11", slli, I,
          R(rd) = src1 << imm);
  INSTPAT("0100000 ????? ????? 101 ????? 00100 11", srai, I,
          R(rd) = (int32_t)src1 >> (imm & 31));
  INSTPAT("0000000 ????? ????? 101 ????? 00100 11", srli, I,
          R(rd) = src1 >> (imm & 31));
  INSTPAT("0100000 ????? ????? 101 ????? 01100 11", sra, R,
          R(rd) = (int32_t)src1 >> (src2 & 31));
  INSTPAT("0000000 ????? ????? 101 ????? 01100 11", srl, R,
          R(rd) = src1 >> (src2 & 31));
  INSTPAT("0000000 ????? ????? 001 ????? 01100 11", sll, R,
          R(rd) = src1 << (src2 & 31));
  INSTPAT("0000000 ????? ????? 000 ????? 01100 11", add, R,
          R(rd) = src1 + src2);
  INSTPAT("0100000 ????? ????? 000 ????? 01100 11", sub, R,
          R(rd) = src1 - src2);
  INSTPAT("0000000 ????? ????? 111 ????? 01100 11", and, R,
          R(rd) = src1 & src2);
  INSTPAT("0000000 ????? ????? 011 ????? 01100 11", sltu, R,
          R(rd) = src1 < src2);
  INSTPAT("0000000 ????? ????? 010 ????? 01100 11", slt, R,
          R(rd) = (int32_t)src1 < (int32_t)src2);
  INSTPAT("0000000 ????? ????? 100 ????? 01100 11", xor, R,
          R(rd) = src1 ^ src2);
  INSTPAT("0000000 ????? ????? 110 ????? 01100 11", or, R, R(rd) = src1 | src2);
  INSTPAT("??????? ????? ????? 110 ????? 00100 11", ori, I, R(rd) = src1 | imm);
  INSTPAT("0000001 ????? ????? 110 ????? 01100 11", rem, R,
          R(rd) = (int32_t)src1 % (int32_t)src2);
  INSTPAT("0000001 ????? ????? 111 ????? 01100 11", remu, R,
          R(rd) = src1 % src2);
  INSTPAT("0000001 ????? ????? 000 ????? 01100 11", mul, R,
          R(rd) = (int32_t)src1 * (int32_t)src2);
  INSTPAT("0000001 ????? ????? 001 ????? 01100 11", mulh, R,
          R(rd) = (int64_t)(int32_t)src1 * (int64_t)(int32_t)src2 >> 32);
  INSTPAT("0000001 ????? ????? 011 ????? 01100 11", mulhu, R,
          R(rd) = (uint64_t)src1 * (uint64_t)src2 >> 32);
  INSTPAT("0000001 ????? ????? 100 ????? 01100 11", DIV, R,
          R(rd) = (int32_t)src1 / (int32_t)src2);
  INSTPAT("0000001 ????? ????? 101 ????? 01100 11", DIVu, R,
          R(rd) = src1 / src2);
  INSTPAT("??????? ????? ????? 111 ????? 00100 11", ANDI, I,
          R(rd) = src1 & imm);
  INSTPAT("??????? ????? ????? 011 ????? 00100 11", SLTIU, I,
          R(rd) = src1 < imm);
  INSTPAT("??????? ????? ????? 010 ????? 00100 11", SLTI, I,
          R(rd) = (int32_t)src1 < (int32_t)imm);
  INSTPAT("??????? ????? ????? 100 ????? 00000 11", lbu, I,
          R(rd) = Mr(src1 + imm, 1));
  INSTPAT("??????? ????? ????? 101 ????? 00000 11", lhu, I,
          R(rd) = Mr(src1 + imm, 2));
  INSTPAT("??????? ????? ????? 010 ????? 00000 11", lw, I,
          R(rd) = Mr(src1 + imm, 4));
  INSTPAT("??????? ????? ????? 001 ????? 00000 11", lh, I,
          R(rd) = SEXT(Mr(src1 + imm, 2), 16));
  INSTPAT("??????? ????? ????? 000 ????? 00000 11", lb, I,
          R(rd) = SEXT(Mr(src1 + imm, 1), 8));
  INSTPAT("0000000 00000 00001 000 00000 11001 11", RET, I, s->dnpc = src1 & ~1;
          ret_flag = true;);
  INSTPAT("??????? ????? ????? 000 ????? 11001 11", JALR, I, R(rd) = s->snpc;
          s->dnpc = (src1 + imm) & ~1; if (rd == 1) call_flag = true;);
  INSTPAT("??????? ????? ????? 000 ????? 01000 11", sb, S,
          Mw(src1 + imm, 1, src2));
  INSTPAT("??????? ????? ????? 001 ????? 01000 11", sh, S,
          Mw(src1 + imm, 2, src2));
  INSTPAT("??????? ????? ????? 010 ????? 01000 11", SW, S,
          Mw(src1 + imm, 4, src2););
  INSTPAT("??????? ????? ????? ??? ????? 11011 11", JAL, J, R(rd) = s->snpc;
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
          CSR(imm & 0xfff) = src1; R(rd) = tmp;
          IFDEF(CONFIG_DIFFTEST, difftest_skip_ref()););
  INSTPAT("??????? ????? ????? 010 ????? 11100 11", csrrs, I,
          word_t tmp = CSR(imm & 0xfff);
          CSR(imm & 0xfff) = tmp | src1; R(rd) = tmp;
          printf("csrrs csr:0x%x src1:0x%x\n", imm & 0xfff, src1);
          IFDEF(CONFIG_DIFFTEST, difftest_skip_ref()););
  INSTPAT("0000000 00000 00000 000 00000 11100 11", ecall, N,
          s->dnpc = isa_raise_intr(0x0000000B, s->pc);
          exc_flag = true; IFDEF(CONFIG_DIFFTEST, difftest_skip_ref()););
  INSTPAT("0011000 00010 00000 000 00000 11100 11", mret, N,
          s->dnpc = CSR(0x341);
          mret_flag = true; IFDEF(CONFIG_DIFFTEST, difftest_skip_ref()););
  INSTPAT("0000000 00001 00000 000 00000 11100 11", ebreak, N,
          NEMUTRAP(s->pc, R(10))); // R(10) is $a0
  INSTPAT("??????? ????? ????? ??? ????? ????? ??", inv, N, INV(s->pc));
  INSTPAT_END();
  Assert(s->dnpc << 30 == 0, "misaligned pc = " FMT_WORD, s->dnpc);
  R(0) = 0; // reset $zero to 0

  return 0;
}

int isa_exec_once(Decode *s) {
  s->snpc = s->pc;
  s->isa.inst = inst_fetch(&s->snpc, 4);
  return decode_exec(s);
}
