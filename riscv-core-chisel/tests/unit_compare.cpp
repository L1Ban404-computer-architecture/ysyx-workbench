// SPDX-License-Identifier: Apache-2.0
#include "Vunit_compare.h"
#include "verilated.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

// A fixed seed keeps failures reproducible across machines and Verilator versions.
static uint32_t randomWord() {
  static uint32_t state = 0x25080230u;
  state ^= state << 13;
  state ^= state >> 17;
  state ^= state << 5;
  return state;
}

int main(int argc, char **argv) {
  Verilated::commandArgs(argc, argv);
  Vunit_compare dut;
  uint64_t samples = 0;
  auto check = [&]() {
    dut.eval();
    if (dut.decodeMismatch || dut.executeMismatch || dut.csrMismatch) {
      std::fprintf(stderr, "FAIL sample=%llu instr=%08x decode=%08x execute=%08x csr=%08x\n",
        static_cast<unsigned long long>(samples), dut.instr,
        dut.decodeMismatch, dut.executeMismatch, dut.csrMismatch);
      std::exit(1);
    }
    ++samples;
  };

  dut.clk = 0;
  dut.rst_n = 0;
  dut.csrOp = 0;
  dut.eval();
  dut.clk = 1;
  dut.eval();
  dut.clk = 0;
  dut.rst_n = 1;
  check();

  // Every opcode/funct3/funct7 combination, with random register/immediate fields.
  for (uint32_t opcode = 0; opcode < 128; ++opcode)
    for (uint32_t funct3 = 0; funct3 < 8; ++funct3)
      for (uint32_t funct7 = 0; funct7 < 128; ++funct7) {
        dut.instr = (randomWord() & 0x01ff8f80u) | opcode | (funct3 << 12) | (funct7 << 25);
        check();
      }

  // CSR address/read-only/write-intent and E-mode register boundary coverage.
  constexpr std::array<uint32_t, 5> registers = {0, 1, 15, 16, 31};
  for (uint32_t address = 0; address < 4096; ++address)
    for (uint32_t funct3 = 0; funct3 < 8; ++funct3)
      for (uint32_t source : registers)
        for (uint32_t destination : registers) {
          dut.instr = (address << 20) | (source << 15) | (funct3 << 12) | (destination << 7) | 0x73;
          check();
        }

  // Explicit SYSTEM encodings are sparse in the random instruction space.
  for (uint32_t instruction : {0x00000073u, 0x00100073u, 0x30200073u}) {
    dut.instr = instruction;
    check();
  }
  constexpr std::array<uint32_t, 8> values = {
    0, 1, 31, 32, 0x7fffffffu, 0x80000000u, 0xfffffffeu, 0xffffffffu
  };
  for (uint32_t op = 0; op < 16; ++op)
    for (uint32_t a : values)
      for (uint32_t b : values) {
        dut.aluOp = op;
        dut.branchOp = op;
        dut.a = a;
        dut.b = b;
        dut.target = a;
        check();
      }

  // Mixed CSR writes, trap entries and returns exercise sequential WARL behavior.
  for (unsigned cycle = 0; cycle < 100000; ++cycle) {
    dut.instr = randomWord();
    dut.a = randomWord();
    dut.b = randomWord();
    dut.aluOp = randomWord() & 15;
    dut.branchOp = randomWord() & 15;
    dut.target = randomWord();
    dut.csrOp = randomWord() & 3;
    dut.csrIndex = randomWord() & 7;
    dut.csrWdata = randomWord();
    dut.trapEpc = randomWord();
    dut.trapCause = randomWord() & 15;
    dut.trapTval = randomWord();
    for (unsigned index = 0; index < 8; ++index) {
      dut.csrReadIndex = index;
      check();
    }
    dut.clk = 1;
    check();
    dut.clk = 0;
    check();
  }
  std::printf("PASS decoder/ALU/branch/CSR equivalence: %llu checked samples\n",
    static_cast<unsigned long long>(samples));
  dut.final();
}
