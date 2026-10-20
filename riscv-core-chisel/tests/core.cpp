// SPDX-License-Identifier: Apache-2.0
#include "VRiscvCore.h"
#include "verilated.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <vector>

namespace {
constexpr uint32_t boot = 0x80000000u, dataBase = 0x1000, handler = boot + 0x400;
constexpr uint32_t poisonAddress = dataBase + 0x80;
uint32_t addi(unsigned d, unsigned s, int imm) { return (uint32_t(imm) & 0xfff) << 20 | s << 15 | d << 7 | 0x13; }
uint32_t add(unsigned d, unsigned a, unsigned b) { return b << 20 | a << 15 | d << 7 | 0x33; }
uint32_t lui(unsigned d, unsigned upper) { return upper << 12 | d << 7 | 0x37; }
uint32_t load(unsigned d, unsigned s, int offset, unsigned f = 2) {
  return (uint32_t(offset) & 0xfff) << 20 | s << 15 | f << 12 | d << 7 | 3;
}
uint32_t store(unsigned s, unsigned base, unsigned offset, unsigned f = 2) {
  return ((offset >> 5) & 0x7f) << 25 | s << 20 | base << 15 | f << 12 | (offset & 31) << 7 | 0x23;
}
uint32_t csr(unsigned d, unsigned address, unsigned source, unsigned f) {
  return address << 20 | source << 15 | f << 12 | d << 7 | 0x73;
}
uint32_t jal(unsigned d, int offset) {
  const auto u = uint32_t(offset);
  return ((u >> 20) & 1) << 31 | ((u >> 1) & 0x3ff) << 21 |
    ((u >> 11) & 1) << 20 | ((u >> 12) & 0xff) << 12 | d << 7 | 0x6f;
}
uint32_t branch(unsigned a, unsigned b, int offset, unsigned f) {
  const auto u = uint32_t(offset);
  return ((u >> 12) & 1) << 31 | ((u >> 5) & 0x3f) << 25 | b << 20 | a << 15 |
    f << 12 | ((u >> 1) & 15) << 8 | ((u >> 11) & 1) << 7 | 0x63;
}
uint32_t jalr(unsigned d, unsigned s, unsigned immediate) { return immediate << 20 | s << 15 | d << 7 | 0x67; }

struct CsrState { uint32_t status = 0x1800, vector = 0, epc = 0, cause = 0, value = 0; };
struct Expected { uint32_t pc, instr, rd, value; CsrState csr; };
struct Program {
  std::map<uint32_t, uint32_t> memory;
  std::vector<Expected> expected;
  CsrState state;
  uint32_t pc = boot;
  const uint32_t poison = store(2, 1, 0x80);

  Program() {
    for (uint32_t a = dataBase; a <= dataBase + 0x100; a += 4) memory[a] = 0;
    // Trap handler skips the faulting instruction and the following poison store.
    memory[handler] = csr(8, 0x342, 0, 2);
    memory[handler + 4] = csr(9, 0x341, 0, 2);
    memory[handler + 8] = csr(10, 0x343, 0, 2);
    memory[handler + 12] = addi(9, 9, 8);
    memory[handler + 16] = csr(0, 0x341, 9, 1);
    memory[handler + 20] = 0x30200073;
  }
  void at(uint32_t address, uint32_t rd = 0, uint32_t value = 0) {
    expected.push_back({address, memory.at(address), rd, value, state});
  }
  void emit(uint32_t instr, uint32_t rd = 0, uint32_t value = 0) {
    memory[pc] = instr; at(pc, rd, value); pc += 4;
  }
  void fault(uint32_t instr, uint32_t cause, uint32_t value, bool fetchError = false) {
    const uint32_t epc = pc;
    if (!fetchError) memory[pc] = instr;
    memory[pc + 4] = poison;
    state.epc = epc; state.cause = cause; state.value = value;
    state.status = 0x1800 | ((state.status & 8) << 4);
    expected.push_back({pc, instr, 0, 0, state});
    at(handler, 8, cause);
    at(handler + 4, 9, epc);
    at(handler + 8, 10, value);
    at(handler + 12, 9, epc + 8);
    state.epc = epc + 8;
    at(handler + 16);
    state.status = 0x1880 | ((state.status & 0x80) >> 4);
    at(handler + 20);
    pc += 8;
  }
};

Program makeProgram() {
  Program p;
  p.emit(lui(1, 1), 1, dataBase);
  p.emit(addi(2, 0, 5), 2, 5);
  p.emit(addi(3, 2, 7), 3, 12);
  p.emit(add(4, 3, 2), 4, 17);
  p.emit(store(4, 1, 0));
  p.emit(load(5, 1, 0), 5, 17);
  p.emit(addi(6, 5, 1), 6, 18);
  p.emit(load(7, 1, 0), 7, 17);
  p.emit(addi(7, 0, 23), 7, 23);
  p.emit(add(8, 7, 0), 8, 23);
  p.emit(lui(2, 0x80ff8), 2, 0x80ff8000);
  p.emit(addi(2, 2, 255), 2, 0x80ff80ff);
  p.emit(store(2, 1, 4));
  p.emit(load(5, 1, 4, 0), 5, 0xffffffff);
  p.emit(load(6, 1, 5, 4), 6, 0x80);
  p.emit(load(7, 1, 6, 1), 7, 0xffff80ff);
  p.emit(load(8, 1, 6, 5), 8, 0x80ff);
  p.emit(store(3, 1, 10, 1));
  p.emit(store(3, 1, 9, 0));
  p.emit(load(9, 1, 8), 9, 0x000c0c00);

  // CSR->CSR and CSR->GPR dependencies are resolved at WB, including rd=x0.
  p.state.status = 0x1888;
  p.emit(csr(9, 0x300, 2, 1), 9, 0x1800);
  p.emit(csr(10, 0x300, 0, 2), 10, 0x1888);
  p.emit(add(11, 10, 6), 11, 0x1908);
  p.state.status = 0x1800;
  p.emit(csr(12, 0x300, 0, 5), 12, 0x1888);
  p.emit(csr(13, 0x300, 0, 2), 13, 0x1800);
  p.emit(add(14, 12, 13), 14, 0x3088);
  p.emit(lui(15, 0x80000), 15, boot);
  p.emit(addi(15, 15, 0x400), 15, handler);
  p.state.vector = handler;
  p.emit(csr(0, 0x305, 15, 1));

  // Store a replacement instruction, drain it with FENCE.I, then execute it.
  const uint32_t replacement = addi(2, 0, 42), patched = boot + 0x200;
  p.memory[patched] = addi(2, 0, 13);
  p.emit(lui(4, 0x80000), 4, boot);
  p.emit(addi(4, 4, 0x200), 4, patched);
  p.emit(lui(15, replacement >> 12), 15, replacement & 0xfffff000);
  p.emit(addi(15, 15, replacement & 0xfff), 15, replacement);
  p.emit(store(15, 4, 0));
  p.emit(0xffff9f8f); // Reserved FENCE.I rs1/rd/imm fields, including E high bits.
  p.emit(jal(0, int(patched - p.pc)));
  p.pc = patched;
  // Keep original memory until the test's data store actually patches it.
  p.expected.push_back({p.pc, replacement, 2, 42, p.state}); p.pc += 4;
  p.emit(branch(2, 0, 8, 0)); // Not taken.
  p.emit(branch(2, 0, 8, 1)); // Taken; following store must be squashed.
  p.memory[p.pc] = p.poison; p.pc += 4;
  p.emit(addi(3, 0, 7), 3, 7);
  const auto link = p.pc + 4;
  p.emit(jal(4, 8), 4, link);
  p.memory[p.pc] = p.poison; p.pc += 4;
  const auto indirectBase = p.pc;
  p.emit(4 << 7 | 0x17, 4, indirectBase); // AUIPC x4,0
  p.emit(addi(4, 4, 16), 4, indirectBase + 16);
  p.emit(jalr(5, 4, 1), 5, indirectBase + 12); // Low target bit is ignored.
  p.memory[p.pc] = p.poison; p.pc += 4;
  p.emit(addi(6, 0, 3), 6, 3);
  const auto loop = p.pc;
  p.emit(addi(6, 6, -1), 6, 2);
  const auto branchPc = p.pc;
  p.emit(branch(6, 0, -4, 1));
  p.at(loop, 6, 1); p.at(branchPc); p.at(loop, 6, 0); p.at(branchPc);
  p.emit(0xffff8f8f); // FENCE ignores all reserved fields without invalidating IF.
  p.emit(addi(2, 0, 8), 2, 8);
  p.state.status = 0x1808;
  p.emit(csr(0, 0x300, 2, 1));

  p.fault(0xffffffff, 2, 0xffffffff);
  p.fault(0x00000073, 11, 0);
  p.fault(0x00100073, 3, 0);
  p.fault(load(7, 1, 1), 4, dataBase + 1);
  p.fault(store(2, 1, 2), 6, dataBase + 2);
  p.fault(load(7, 0, 0), 5, 0);
  p.fault(store(2, 0, 4), 7, 4);
  p.fault(jal(0, 2), 0, p.pc + 2);
  p.emit(addi(4, 0, 2), 4, 2);
  p.fault(jalr(5, 4, 0), 0, 2);
  p.fault(0x00008073, 2, 0x00008073); // SYSTEM reserved fields must match exactly.
#if TEST_RVE
  p.fault(addi(16, 0, 1), 2, addi(16, 0, 1));
#else
  p.emit(addi(16, 0, 1), 16, 1);
#endif
  p.emit(csr(2, 0xf11, 0, 2), 2, 0x79737978);
  p.emit(addi(3, 0, 0), 3, 0);
  p.fault(csr(0, 0xf11, 3, 2), 2, csr(0, 0xf11, 3, 2)); // Nonzero rs index, zero value.
  p.fault(csr(0, 0x301, 0, 2), 2, csr(0, 0x301, 0, 2));

  const auto resume = p.pc + 4, faultPc = boot + 0x3000;
  p.emit(jal(0, int(faultPc - p.pc)));
  p.pc = faultPc;
  p.fault(0, 1, faultPc, true);
  p.emit(jal(0, int(resume - p.pc)));
  p.pc = resume;
  p.emit(addi(15, 0, 0x5a), 15, 0x5a);
  p.memory[p.pc] = jal(0, 0);
  return p;
}

struct Pending { bool valid = false, write = false, error = false; unsigned delay = 0; uint32_t data = 0; };
void run(unsigned regime) {
  Program program = makeProgram();
  VRiscvCore dut;
  uint32_t rng = 0x25080230u + regime;
  auto random = [&]() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; };
  auto latency = [&]() { return regime == 0 ? 1u : 1u + random() % (regime == 1 ? 3u : 11u); };
  Pending instruction, data;
  unsigned retired = 0, invalidations = 0;
  dut.io_bootPc = boot;
  dut.io_imem_req_ready = 0; dut.io_imem_rsp_valid = 0;
  dut.io_dmem_req_ready = 0; dut.io_dmem_rsp_valid = 0;
  dut.reset = 1;
  for (unsigned n = 0; n < 5; ++n) { dut.clock = 0; dut.eval(); dut.clock = 1; dut.eval(); }
  dut.reset = 0;

  for (unsigned cycle = 0; cycle < 30000; ++cycle) {
    dut.clock = 0;
    dut.eval();
    const bool flush = dut.io_flush;
    if (flush) instruction.valid = false;
    dut.io_imem_rsp_valid = instruction.valid && instruction.delay == 0;
    dut.io_imem_rsp_bits_rdata = instruction.data;
    dut.io_imem_rsp_bits_error = instruction.error;
    dut.io_dmem_rsp_valid = data.valid && data.delay == 0;
    dut.io_dmem_rsp_bits_rdata = data.data;
    dut.io_dmem_rsp_bits_error = data.error;
    dut.eval();
    const bool instructionDone = dut.io_imem_rsp_valid && dut.io_imem_rsp_ready;
    const bool dataDone = dut.io_dmem_rsp_valid && dut.io_dmem_rsp_ready;
    dut.io_imem_req_ready = (!instruction.valid || instructionDone) && (regime == 0 || (random() & 3) != 0);
    dut.io_dmem_req_ready = (!data.valid || dataDone) && (regime == 0 || (random() & 3) != 0);
    dut.eval();

    auto fail = [&](const char *reason) {
      std::fprintf(stderr, "FAIL CPU regime=%u cycle=%u retired=%u: %s\n", regime, cycle, retired, reason);
      std::exit(1);
    };
    if (dut.io_invalidate) {
      ++invalidations;
      if (data.valid && !dataDone) fail("FENCE.I ran before the older data transaction drained");
    }
    if (dut.io_retire_valid) {
      if (retired >= program.expected.size()) fail("unexpected retirement");
      const auto &e = program.expected[retired];
      if (dut.io_retire_pc != e.pc || dut.io_retire_instr != e.instr ||
          bool(dut.io_retire_gpr_we) != bool(e.rd) || (e.rd &&
          (dut.io_retire_gpr_waddr != e.rd || dut.io_retire_gpr_wdata != e.value))) {
        std::fprintf(stderr, " expected pc=%08x instr=%08x x%u=%08x; actual pc=%08x instr=%08x x%u=%08x we=%u\n",
          e.pc, e.instr, e.rd, e.value, dut.io_retire_pc, dut.io_retire_instr,
          dut.io_retire_gpr_waddr, dut.io_retire_gpr_wdata, dut.io_retire_gpr_we);
        fail("retirement does not match the directed program");
      }
      if (dut.io_retire_mstatus != e.csr.status || dut.io_retire_mtvec != e.csr.vector ||
          dut.io_retire_mepc != e.csr.epc || dut.io_retire_mcause != e.csr.cause || dut.io_retire_mtval != e.csr.value)
        fail("CSR state is not precise at retirement");
      ++retired;
    }

    if (instructionDone) instruction.valid = false;
    if (dataDone) data.valid = false;
    if (instruction.valid && instruction.delay) --instruction.delay;
    if (data.valid && data.delay) --data.delay;
    if (dut.io_imem_req_valid && dut.io_imem_req_ready) {
      const auto address = dut.io_imem_req_bits_addr;
      const auto it = program.memory.find(address);
      instruction = {true, false, it == program.memory.end(), latency() - 1,
        it == program.memory.end() ? 0 : it->second};
    }
    if (dut.io_dmem_req_valid && dut.io_dmem_req_ready) {
      const uint32_t address = dut.io_dmem_req_bits_addr, aligned = address & ~3u;
      if (address == poisonAddress) fail("a younger store escaped a branch or precise exception");
      const auto it = program.memory.find(aligned);
      const bool error = it == program.memory.end();
      const uint32_t old = error ? 0 : it->second;
      if (dut.io_dmem_req_bits_write && !error) {
        const auto size = dut.io_dmem_req_bits_size;
        const uint32_t mask = (size == 0 ? 0xffu : size == 1 ? 0xffffu : 0xffffffffu) << ((address & 3) * 8);
        program.memory[aligned] = (old & ~mask) | (dut.io_dmem_req_bits_wdata & mask);
      }
      data = {true, bool(dut.io_dmem_req_bits_write), error, latency() - 1, old};
    }
    dut.clock = 1;
    dut.eval();
    if (retired == program.expected.size()) {
      if (invalidations != 1) fail("wrong number of FENCE.I invalidations");
      std::printf("PASS CPU RV32%s regime=%u: %u retirements, %u cycles; hazards/CSR/branches/FENCE.I/precise traps\n",
        TEST_RVE ? "E" : "I", regime, retired, cycle + 1);
      dut.final();
      return;
    }
  }
  std::fprintf(stderr, "FAIL CPU regime=%u: timeout after %u retirements\n", regime, retired);
  std::exit(1);
}
} // namespace

int main(int argc, char **argv) {
  Verilated::commandArgs(argc, argv);
  for (unsigned regime = 0; regime < 3; ++regime) run(regime);
}
