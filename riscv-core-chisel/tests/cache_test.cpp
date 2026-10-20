// SPDX-License-Identifier: Apache-2.0
#include "Vcache.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <random>
#include <stdexcept>
#include <utility>

static constexpr unsigned Words = BLOCK_BYTES / 4;
static void check(bool condition, const char *message) {
  if (!condition) throw std::runtime_error(message);
}
static std::uint32_t rom(std::uint32_t address, unsigned epoch) {
  // A stable, non-periodic word value, changed only by a code invalidation.
  auto value = (address >> 2) ^ (0x9e3779b9u * (epoch + 1));
  value ^= value >> 16;
  value *= 0x85ebca6bu;
  return value ^ (value >> 13);
}

struct Events {
  bool request = false, response = false, responseValid = false, error = false;
  std::uint32_t data = 0;
  bool address = false, firstError = false;
  std::uint32_t addressValue = 0;
};

class Bench {
  Vcache dut;
  bool active = false;
  std::uint32_t start = 0;
  unsigned beat = 0, errorKind = 0, errorBeat = 0;
  std::optional<std::pair<unsigned, unsigned>> forcedFault;
public:
  std::mt19937 random{0x43414348u + BLOCK_BYTES + SET_COUNT * WAY_COUNT};
  unsigned epoch = 0, addresses = 0, refills = 0;
  Bench() {
    dut.clock = 0;
    dut.reset = 1;
    dut.eval();
    dut.clock = 1;
    dut.eval();
    dut.clock = 0;
    dut.reset = 0;
  }
  bool idle() const { return !active; }
  void inject(unsigned kind, unsigned at) { forcedFault = std::pair{kind, at}; }
  void checkStats(unsigned requests, unsigned hits, unsigned misses) const {
    check(dut.io_stats_requestCount == requests && dut.io_stats_hitCount == hits &&
      dut.io_stats_hitResponseCount == hits && dut.io_stats_missResponseCount == misses,
      "cache performance counters disagree with completed classified requests");
  }
  Events cycle(bool valid = false, std::uint32_t address = 0, bool ready = true,
               bool flush = false, bool invalidate = false, bool faults = false) {
    if (invalidate) ++epoch;
    dut.io_bus_req_valid = valid;
    dut.io_bus_req_bits_addr = address;
    dut.io_bus_req_bits_write = 0;
    dut.io_bus_req_bits_size = 2;
    dut.io_bus_req_bits_wdata = 0;
    dut.io_bus_rsp_ready = ready;
    dut.io_flush = flush;
    dut.io_invalidate = invalidate;
    dut.io_axi_aw_ready = 0;
    dut.io_axi_w_ready = 0;
    dut.io_axi_b_valid = 0;
    dut.io_axi_b_bits_resp = 0;
    dut.io_axi_b_bits_id = 0;
    dut.io_axi_ar_ready = !active && random() % 3 != 0;
    const bool bad = beat == errorBeat;
    const bool last = (errorKind == 3 && bad) ||
      (beat == Words - 1 && errorKind != 4);
    const auto beatAddress = (start & ~(BLOCK_BYTES - 1u)) |
      ((start + beat * 4u) & (BLOCK_BYTES - 1u));
    dut.io_axi_r_valid = active && random() % 3 != 0;
    dut.io_axi_r_bits_resp = errorKind == 1 && bad ? 2 : 0;
    dut.io_axi_r_bits_id = errorKind == 2 && bad ? 7 : 0;
    dut.io_axi_r_bits_last = last;
    dut.io_axi_r_bits_data = rom(beatAddress, epoch);
    dut.eval();
    Events event;
    event.request = dut.io_bus_req_valid && dut.io_bus_req_ready;
    event.responseValid = dut.io_bus_rsp_valid;
    event.response = event.responseValid && ready;
    event.error = dut.io_bus_rsp_bits_error;
    event.data = dut.io_bus_rsp_bits_rdata;
    event.address = dut.io_axi_ar_valid && dut.io_axi_ar_ready;
    event.addressValue = dut.io_axi_ar_bits_addr;
    const bool read = dut.io_axi_r_valid && dut.io_axi_r_ready;
    if (event.address) {
      check(!active, "more than one AXI refill in flight");
      check(dut.io_axi_ar_bits_len == Words - 1 && dut.io_axi_ar_bits_size == 2 &&
        dut.io_axi_ar_bits_id == 0 && dut.io_axi_ar_bits_burst == (Words == 1 ? 1 : 2),
        "incorrect critical-word-first AXI burst attributes");
      start = event.addressValue;
      beat = 0;
      errorKind = faults ? random() % 5 : 0;
      errorBeat = random() % Words;
      if (forcedFault) {
        errorKind = forcedFault->first;
        errorBeat = forcedFault->second;
        forcedFault.reset();
      }
      if (errorKind == 3) {
        if (Words == 1) errorKind = 4;
        else errorBeat %= std::max(1u, Words - 1);
      }
      event.firstError = ((errorKind == 1 || errorKind == 2) && errorBeat == 0) ||
        (errorKind == 3 && errorBeat == 0) || (errorKind == 4 && Words == 1);
      active = true;
      ++addresses;
    }
    if (read) {
      check(active, "AXI response without a request");
      if (last || beat == Words - 1) { active = false; ++refills; }
      else ++beat;
    }
    dut.clock = 1;
    dut.eval();
    dut.clock = 0;
    dut.eval();
    return event;
  }
  void drain() {
    for (unsigned i = 0; i < 1000; ++i) {
      const auto event = cycle();
      check(!event.responseValid, "canceled request produced a late response");
      if (!active && i > 8) return;
    }
    throw std::runtime_error("refill did not drain");
  }
};

/** The policy oracle stores per-way access times. Tree-PLRU selects the older
 * subtree recursively, rather than mirroring the RTL's encoded tree bits. */
class ReplacementModel {
  struct Line { bool valid = false; std::uint32_t number = 0; unsigned touched = 0; };
  std::array<std::array<Line, WAY_COUNT>, SET_COUNT> lines{};
  std::array<unsigned, SET_COUNT> next{};
  unsigned time = 0;
public:
  void invalidate() {
    for (auto &set : lines) for (auto &line : set) line.valid = false;
  }
  bool access(std::uint32_t address) {
    const auto number = address / BLOCK_BYTES;
    const unsigned set = number % SET_COUNT;
    auto &entries = lines[set];
    for (auto &entry : entries) {
      if (entry.valid && entry.number == number) { entry.touched = ++time; return true; }
    }
    unsigned victim = WAY_COUNT;
    for (unsigned i = 0; i < WAY_COUNT; ++i)
      if (!entries[i].valid) { victim = i; break; }
    if (victim == WAY_COUNT) {
      if (POLICY == 0) victim = 0;
      else if (POLICY == 1) victim = next[set];
      else {
        unsigned lo = 0, hi = WAY_COUNT;
        while (hi - lo > 1) {
          const unsigned mid = (lo + hi) / 2;
          unsigned left = 0, right = 0;
          for (unsigned i = lo; i < mid; ++i) left = std::max(left, entries[i].touched);
          for (unsigned i = mid; i < hi; ++i) right = std::max(right, entries[i].touched);
          if (left <= right) hi = mid;
          else lo = mid;
        }
        victim = lo;
      }
    }
    next[set] = (victim + 1) % WAY_COUNT;
    entries[victim] = {true, number, ++time};
    return false;
  }
};

int main() {
  Bench bench;
  ReplacementModel model;
  unsigned hits = 0, misses = 0;
  for (unsigned transaction = 0; transaction < 1200; ++transaction) {
    if (transaction % 151 == 150) {
      bench.cycle(false, 0, true, true, true);
      bench.drain();
      model.invalidate();
    }
    const unsigned set = bench.random() % SET_COUNT;
    const unsigned tag = bench.random() % (WAY_COUNT + 3);
    const auto address = 0x30000000u + ((tag * SET_COUNT + set) * BLOCK_BYTES) +
      (bench.random() % Words) * 4;
    const bool expectedHit = model.access(address);
    const auto before = bench.addresses;
    bool accepted = false, finished = false;
    for (unsigned cycle = 0; cycle < 1000 && !finished; ++cycle) {
      const auto event = bench.cycle(!accepted, address, bench.random() % 3 != 0);
      accepted |= event.request;
      if (event.responseValid) {
        check(accepted && !event.error && event.data == rom(address, bench.epoch),
          "directed request returned incorrect ROM data");
      }
      finished = event.response;
    }
    check(finished, "directed CPU request deadlocked");
    bench.drain();
    check(bench.addresses - before == (expectedHit ? 0u : 1u),
      "cache miss/hit differs from the independent replacement model");
    hits += expectedHit;
    misses += !expectedHit;
  }
  check(hits && misses, "replacement matrix did not exercise hits and misses");
  bench.checkStats(1200, hits, misses);

  // A bad later beat must leave the line invalid even when the critical word
  // was already delivered successfully. Re-reading it must issue another AR.
  for (const auto [kind, at] : std::array<std::pair<unsigned, unsigned>, 6>{{
      {1, 0}, {2, 0}, {1, Words - 1}, {2, Words - 1}, {3, 0}, {4, Words - 1}}}) {
    bench.cycle(false, 0, true, true, true);
    bench.drain();
    const auto address = 0x31000000u + (Words - 1) * 4u;
    bench.inject(kind, at);
    for (unsigned attempt = 0; attempt < 2; ++attempt) {
      const auto before = bench.addresses;
      bool accepted = false, finished = false;
      const bool firstFault = kind == 3 || (kind == 4 && Words == 1) ||
        ((kind == 1 || kind == 2) && at == 0);
      for (unsigned cycle = 0; cycle < 1000 && !finished; ++cycle) {
        const auto event = bench.cycle(!accepted, address);
        accepted |= event.request;
        if (event.responseValid) {
          check(event.error == (attempt == 0 && firstFault), "incorrect fault response");
          if (!event.error) check(event.data == rom(address, bench.epoch), "fault data mismatch");
        }
        finished = event.response;
      }
      check(finished, "fault transaction did not complete");
      bench.drain();
      check(bench.addresses == before + 1, "erroneous refill left a valid cache line");
    }
  }

  struct Pending { std::uint32_t address; unsigned epoch; bool error = false; };
  std::optional<Pending> pending;
  std::optional<std::uint32_t> held;
  unsigned completed = 0, canceled = 0, invalidated = 0, faults = 0;
  for (unsigned cycle = 0; cycle < 25000; ++cycle) {
    const bool invalidate = bench.random() % 173 == 0;
    const bool flush = invalidate || bench.random() % 53 == 0;
    if (flush) {
      canceled += pending.has_value();
      pending.reset();
      held.reset();
    } else if (!held && !pending && bench.random() % 3 != 0) {
      held = 0x30000000u + (bench.random() % (SET_COUNT * (WAY_COUNT + 5) * Words)) * 4;
    }
    const auto event = bench.cycle(held.has_value(), held.value_or(0),
      bench.random() % 3 != 0, flush, invalidate, true);
    invalidated += invalidate;
    if (event.request) {
      check(!pending, "CPU admitted a second request while one was pending");
      pending = Pending{*held, bench.epoch, false};
      held.reset();
    }
    if (event.address && pending && event.addressValue == pending->address)
      pending->error = event.firstError;
    if (event.responseValid) {
      check(pending.has_value(), "flush allowed an orphan CPU response");
      check(event.error == pending->error, "first-beat AXI error was not propagated");
      if (!event.error)
        check(event.data == rom(pending->address, pending->epoch),
          "random request returned stale or incorrectly wrapped ROM data");
    }
    if (event.response) {
      faults += event.error;
      ++completed;
      pending.reset();
    }
  }
  bench.cycle(false, 0, true, true, false);
  bench.drain();
  check(completed && canceled && invalidated && faults, "missing random cache coverage");
  std::printf("ICache %dB/%d sets/%d ways/policy%d PASS: %u modeled hits, %u misses; "
    "%u random completions, %u cancellations, %u invalidations, %u fault responses\n",
    BLOCK_BYTES, SET_COUNT, WAY_COUNT, POLICY, hits, misses, completed, canceled,
    invalidated, faults);
}
