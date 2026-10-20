// SPDX-License-Identifier: Apache-2.0
// Adapt the Chisel specialization to the existing interface-based FV workload.
// The tested hardware is generated with the harness's 8-byte / 4-set / 2-way geometry.
module icache
  import riscv_bus_pkg::*;
  import icache_pkg::*;
#(
  parameter int unsigned AddrWidth = ICacheAddrWidth,
  parameter int unsigned DataWidth = ICacheDataWidth,
  parameter int unsigned IdWidth = 4,
  parameter int unsigned AxiId = ICACHE_AXI_ID,
  parameter int unsigned BlockBytes = 8,
  parameter int unsigned SetCount = ICacheSetCount,
  parameter int unsigned WayCount = ICacheWayCount,
  parameter icache_replacement_policy_e ReplacementPolicy = ICacheReplacementPolicy
) (
  input logic clk_i,
  input logic rst_ni,
  input logic flush_i,
  input logic invalidate_i,
  core_bus_if.slave core_bus,
  axi4_if.master axi,
  output icache_performance_payload_t performance_o
);

  initial begin
    assert (AddrWidth == 32 && DataWidth == 32 && IdWidth == 4 && AxiId == 0);
    assert (BlockBytes == 8 && SetCount == 4 && WayCount == 2);
    assert (ReplacementPolicy == ICACHE_REPLACEMENT_ROUND_ROBIN);
  end

  ChiselICacheFormal u_cache (
    .clock(clk_i),
    .reset(!rst_ni),
    .io_flush(flush_i),
    .io_invalidate(invalidate_i),
    .io_bus_req_valid(core_bus.req_valid),
    .io_bus_req_ready(core_bus.req_ready),
    .io_bus_req_bits_addr(core_bus.req_payload.addr),
    .io_bus_req_bits_write(core_bus.req_payload.write),
    .io_bus_req_bits_size(core_bus.req_payload.size),
    .io_bus_req_bits_wdata(core_bus.req_payload.wdata),
    .io_bus_rsp_valid(core_bus.rsp_valid),
    .io_bus_rsp_ready(core_bus.rsp_ready),
    .io_bus_rsp_bits_rdata(core_bus.rsp_payload.rdata),
    .io_bus_rsp_bits_error(core_bus.rsp_payload.error),
    .io_axi_aw_valid(axi.awvalid),
    .io_axi_aw_ready(axi.awready),
    .io_axi_aw_bits_addr(axi.aw_payload.addr),
    .io_axi_aw_bits_id(axi.aw_payload.id),
    .io_axi_aw_bits_len(axi.aw_payload.len),
    .io_axi_aw_bits_size(axi.aw_payload.size),
    .io_axi_aw_bits_burst(axi.aw_payload.burst),
    .io_axi_w_valid(axi.wvalid),
    .io_axi_w_ready(axi.wready),
    .io_axi_w_bits_data(axi.w_payload.data),
    .io_axi_w_bits_strb(axi.w_payload.strb),
    .io_axi_w_bits_last(axi.w_payload.last),
    .io_axi_b_valid(axi.bvalid),
    .io_axi_b_ready(axi.bready),
    .io_axi_b_bits_resp(axi.b_payload.resp),
    .io_axi_b_bits_id(axi.b_payload.id),
    .io_axi_ar_valid(axi.arvalid),
    .io_axi_ar_ready(axi.arready),
    .io_axi_ar_bits_addr(axi.ar_payload.addr),
    .io_axi_ar_bits_id(axi.ar_payload.id),
    .io_axi_ar_bits_len(axi.ar_payload.len),
    .io_axi_ar_bits_size(axi.ar_payload.size),
    .io_axi_ar_bits_burst(axi.ar_payload.burst),
    .io_axi_r_valid(axi.rvalid),
    .io_axi_r_ready(axi.rready),
    .io_axi_r_bits_resp(axi.r_payload.resp),
    .io_axi_r_bits_data(axi.r_payload.data),
    .io_axi_r_bits_last(axi.r_payload.last),
    .io_axi_r_bits_id(axi.r_payload.id),
    .io_stats_requestCount(performance_o.request_count),
    .io_stats_hitCount(performance_o.hit_count),
    .io_stats_hitResponseCount(performance_o.hit_response_count),
    .io_stats_hitLatencyCycleSum(performance_o.hit_latency_cycle_sum),
    .io_stats_missResponseCount(performance_o.miss_response_count),
    .io_stats_missLatencyCycleSum(performance_o.miss_latency_cycle_sum)
  );

endmodule
