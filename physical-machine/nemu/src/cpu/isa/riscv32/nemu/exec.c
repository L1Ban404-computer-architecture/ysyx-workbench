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
#include <cpu/decode.h>
#include <debugger.h>
#include <isa.h>
#include <platform.h>

extern CPU_state cpu;
DebugInfo debug_info;
bool updateflag = true;
__attribute__((noinline)) void invalid_inst(vaddr_t thispc) {
  uint32_t temp[2];
  vaddr_t pc = thispc;
  temp[0] = inst_fetch(&pc, 4);
  temp[1] = inst_fetch(&pc, 4);

  uint8_t *p = (uint8_t *)temp;
  printf("invalid opcode(PC = " FMT_WORD "):\n"
         "\t%02x %02x %02x %02x %02x %02x %02x %02x ...\n"
         "\t%08x %08x...\n",
         thispc, p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7], temp[0],
         temp[1]);
  printf("There are two cases which will trigger this unexpected exception:\n"
         "1. The instruction at PC = " FMT_WORD " is not implemented.\n"
         "2. Something is implemented incorrectly.\n",
         thispc);
  printf("Find this PC(" FMT_WORD
         ") in the disassembling result to distinguish which case it is.\n\n",
         thispc);
  printf(ANSI_FMT("If it is the first case, see\n%s\nfor more details.\n\n"
                  "If it is the second case, remember:\n"
                  "* The machine is always right!\n"
                  "* Every line of untested code is always wrong!\n\n",
                  ANSI_FG_RED),
         isa_logo);

  set_engine_state(ENGINE_ABORT, thispc, -1);
}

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

static void decode_exec(Decode *s) {
  s->dnpc = s->snpc;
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
          IFDEF(CONFIG_FTRACE, debug_info.ret_flag = true;));
  INSTPAT("??????? ????? ????? 000 ????? 11001 11", JALR, I, GPR(rd) = s->snpc;
          s->dnpc = (src1 + imm) & ~1;
          IFDEF(CONFIG_FTRACE, if (rd == 1) debug_info.call_flag = true;));
  INSTPAT("??????? ????? ????? 000 ????? 01000 11", sb, S,
          Mw(src1 + imm, 1, src2));
  INSTPAT("??????? ????? ????? 001 ????? 01000 11", sh, S,
          Mw(src1 + imm, 2, src2));
  INSTPAT("??????? ????? ????? 010 ????? 01000 11", SW, S,
          Mw(src1 + imm, 4, src2););
  INSTPAT("??????? ????? ????? ??? ????? 11011 11", JAL, J, GPR(rd) = s->snpc;
          s->dnpc = s->pc + imm;
          IFDEF(CONFIG_FTRACE, if (rd == 1) debug_info.call_flag = true;));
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
          IFDEF(CONFIG_ETRACE, debug_info.exc_flag = true;);
          IFDEF(CONFIG_DIFFTEST, difftest_skip_ref()););
  INSTPAT("0011000 00010 00000 000 00000 11100 11", mret, N,
          s->dnpc = CSR(csr_num[MEPC]);
          IFDEF(CONFIG_ETRACE, debug_info.mret_flag = true;);
          IFDEF(CONFIG_DIFFTEST, difftest_skip_ref()););
  INSTPAT("0000000 00001 00000 000 00000 11100 11", ebreak, N,
          NEMUTRAP(s->pc, GPR(10));
          IFDEF(CONFIG_DIFFTEST, difftest_skip_ref());); // GPR(10) is $a0
  INSTPAT("??????? ????? ????? ??? ????? ????? ??", inv, N, INV(s->pc);
          IFDEF(CONFIG_DIFFTEST, difftest_skip_ref()););
  INSTPAT_END();
  Assert(s->dnpc << 30 == 0, "misaligned pc = " FMT_WORD, s->dnpc);
  GPR(0) = 0; // reset $zero to 0
}

void cpu_exec_once(Decode *s) {
  debug_info = (DebugInfo){.cpu = &cpu, .s = s};
  s->pc = cpu.pc;
  s->snpc = s->pc;
  s->isa.inst = inst_fetch(&s->snpc, 4);
  decode_exec(s);
  cpu.pc = s->dnpc;
}
