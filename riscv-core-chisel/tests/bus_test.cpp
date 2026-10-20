// SPDX-License-Identifier: Apache-2.0
#include "Vbus.h"
#include <cstdint>
#include <cstdio>
#include <random>
#include <stdexcept>

static void check(bool condition, const char *message) {
  if (!condition) throw std::runtime_error(message);
}

static void tick(Vbus &dut) {
  dut.clock = 1;
  dut.eval();
  dut.clock = 0;
  dut.eval();
}

int main() {
  Vbus dut;
  std::mt19937 random(0x41584934);
  dut.clock = 0;
  dut.reset = 1;
  dut.eval();
  tick(dut);
  dut.reset = 0;
  unsigned splitWrites = 0, sameCycle = 0, errors = 0, backpressure = 0;
  for (unsigned transaction = 0; transaction < 6000; ++transaction) {
    const bool write = random() & 1;
    const unsigned size = random() % 3;
    const std::uint32_t addr = random() & ~(static_cast<std::uint32_t>(1 << size) - 1);
    const std::uint32_t data = random(), readData = random();
    const unsigned response = random() % 5 == 0 ? 2 : 0;
    const unsigned responseId = random() % 7 == 0 ? 9 : 1;
    const bool responseLast = random() % 11 != 0;
    const bool expectedError = response || responseId != 1 || (!write && !responseLast);
    const unsigned expectedStrobe = ((1u << (1u << size)) - 1u) << (addr & 3u);
    bool accepted = false, aw = false, w = false, ar = false;
    bool responseAvailable = false, finished = false, observedSplit = false;
    for (unsigned cycle = 0; cycle < 1000 && !finished; ++cycle) {
      dut.io_bus_req_valid = !accepted;
      dut.io_bus_req_bits_addr = addr;
      dut.io_bus_req_bits_write = write;
      dut.io_bus_req_bits_size = size;
      dut.io_bus_req_bits_wdata = data;
      dut.io_bus_rsp_ready = random() % 3 != 0;
      dut.io_axi_aw_ready = random() % 3 != 0;
      dut.io_axi_w_ready = random() % 3 != 0;
      dut.io_axi_ar_ready = random() % 3 != 0;
      const bool mayRespond = write ? ((aw || dut.io_axi_aw_ready) &&
        (w || dut.io_axi_w_ready)) : (ar || dut.io_axi_ar_ready);
      if (mayRespond && random() % 3 != 0) responseAvailable = true;
      dut.io_axi_b_valid = write && responseAvailable;
      dut.io_axi_b_bits_resp = response;
      dut.io_axi_b_bits_id = responseId;
      dut.io_axi_r_valid = !write && responseAvailable;
      dut.io_axi_r_bits_resp = response;
      dut.io_axi_r_bits_id = responseId;
      dut.io_axi_r_bits_data = readData;
      dut.io_axi_r_bits_last = responseLast;
      dut.eval();

      if (dut.io_axi_aw_valid) {
        check(write && !aw, "AW repeated or presented for a read");
        check(dut.io_axi_aw_bits_addr == addr && dut.io_axi_aw_bits_size == size,
          "AW address/size changed under backpressure");
      }
      if (dut.io_axi_w_valid) {
        check(write && !w, "W repeated or presented for a read");
        check(dut.io_axi_w_bits_data == data && dut.io_axi_w_bits_strb == expectedStrobe,
          "write byte lanes or data changed");
      }
      if (dut.io_axi_ar_valid) {
        check(!write && !ar, "AR repeated or presented for a write");
        check(dut.io_axi_ar_bits_addr == addr && dut.io_axi_ar_bits_size == size,
          "AR address/size changed under backpressure");
      }
      aw |= dut.io_axi_aw_valid && dut.io_axi_aw_ready;
      w |= dut.io_axi_w_valid && dut.io_axi_w_ready;
      ar |= dut.io_axi_ar_valid && dut.io_axi_ar_ready;
      observedSplit |= aw != w;
      const bool requestFire = dut.io_bus_req_valid && dut.io_bus_req_ready;
      if (requestFire) {
        check(!accepted, "CoreBus request accepted twice");
        check(write ? aw && w : ar, "CoreBus request accepted before AXI request");
        accepted = true;
      }
      if (dut.io_bus_rsp_valid) {
        check(accepted && responseAvailable, "response without an accepted request");
        check(static_cast<bool>(dut.io_bus_rsp_bits_error) == expectedError,
          "AXI response error/ID/RLAST not propagated");
        check(dut.io_bus_rsp_bits_rdata == (write ? 0u : readData), "read data mismatch");
        if (!dut.io_bus_rsp_ready) ++backpressure;
        if (dut.io_bus_rsp_ready) {
          finished = true;
          sameCycle += requestFire;
          errors += expectedError;
        }
      }
      tick(dut);
    }
    check(finished, "AXI transaction deadlocked");
    splitWrites += write && observedSplit;
  }
  check(splitWrites && sameCycle && errors && backpressure, "missing protocol coverage");
  std::printf("MemAxi PASS: 6000 transactions, %u split AW/W, %u same-cycle responses, "
    "%u errors, %u stalled responses\n", splitWrites, sameCycle, errors, backpressure);
}
