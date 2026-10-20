// SPDX-License-Identifier: Apache-2.0
#include "Vbtb.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <random>
#include <stdexcept>

struct Entry {
  bool valid = false;
  std::uint32_t pc = 0, target = 0;
  bool taken = false;
};

int main() {
  Vbtb dut;
  std::mt19937 random(0x42544234);
  std::array<Entry, 4> entries{};
  unsigned next = 0, hits = 0, allocations = 0, invalidations = 0;
  dut.clock = 0;
  dut.reset = 1;
  dut.eval();
  dut.clock = 1;
  dut.eval();
  dut.clock = 0;
  dut.reset = 0;
  for (unsigned cycle = 0; cycle < 50000; ++cycle) {
    const std::uint32_t query = 0x30000000u + 4u * (random() % 16);
    const std::uint32_t pc = 0x30000000u + 4u * (random() % 16);
    const std::uint32_t target = random() & ~3u;
    const unsigned branch = random() % 9;
    const bool backward = random() & 1;
    const bool valid = random() % 4 != 0;
    const bool invalidate = random() % 79 == 0;
    dut.io_pc = query;
    dut.io_invalidate = invalidate;
    dut.io_update_valid = valid;
    dut.io_update_bits_pc = pc;
    dut.io_update_bits_target = target;
    dut.io_update_bits_branch = branch;
    dut.io_update_bits_backward = backward;
    dut.eval();
    bool taken = false;
    std::uint32_t expected = 0;
    for (const auto &entry : entries) {
      if (!invalidate && entry.valid && entry.pc == query) {
        taken = entry.taken;
        expected = taken ? entry.target : 0;
        ++hits;
      }
    }
    if (static_cast<bool>(dut.io_taken) != taken || dut.io_target != expected)
      throw std::runtime_error("BTB prediction differs from the full-PC BTFN model");
    if (invalidate) {
      for (auto &entry : entries) entry.valid = false;
      ++invalidations;
    } else if (valid && (branch == 1 || branch >= 3)) {
      unsigned way = 4;
      for (unsigned i = 0; i < 4; ++i)
        if (entries[i].valid && entries[i].pc == pc) { way = i; break; }
      const bool hit = way != 4;
      if (!hit) {
        for (unsigned i = 0; i < 4; ++i)
          if (!entries[i].valid) { way = i; break; }
        if (way == 4) way = next;
        next = (way + 1) % 4;
        ++allocations;
      }
      entries[way] = {true, pc, static_cast<std::uint32_t>(target), branch == 1 || backward};
    }
    dut.clock = 1;
    dut.eval();
    dut.clock = 0;
    dut.eval();
  }
  if (!hits || !allocations || !invalidations) throw std::runtime_error("missing BTB coverage");
  std::printf("BTB PASS: 50000 cycles, %u hits, %u allocations, %u invalidations\n",
    hits, allocations, invalidations);
}
