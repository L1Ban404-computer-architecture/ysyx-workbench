// SPDX-License-Identifier: Apache-2.0
// A direct consumer of the published core module, CoreBus modports and debug structs.
module core_abi_memory (
  input logic clk_i, rst_ni, flush_i,
  core_bus_if.slave bus,
  output logic observation_o
);
  assign bus.req_ready = rst_ni;
  assign bus.rsp_valid = rst_ni && !flush_i;
  assign bus.rsp_payload = '{rdata:32'h0000_0013, error:1'b0};
  assign observation_o = ^{clk_i, bus.req_payload.addr, bus.req_payload.write,
    bus.req_payload.size, bus.req_payload.wdata, bus.req_valid, bus.rsp_ready,
    bus.req_fire, bus.rsp_fire};
endmodule

module core_abi_consumer (
  input logic clk_i, rst_ni,
  input riscv_core_pkg::pc_t boot_pc_i,
  output logic observation_o
);
  core_bus_if imem();
  core_bus_if dmem();
  logic flush, invalidate, imemObservation, dmemObservation;
`ifndef SYNTHESIS
  logic retireValid;
  riscv_debug_pkg::retire_debug_payload_t retire;
  riscv_debug_pkg::performance_debug_payload_t performance;
`endif
  riscv_core_impl cpu(.clk_i, .rst_ni, .boot_pc_i, .imem, .dmem,
    .imem_flush_o(flush), .imem_invalidate_o(invalidate)
`ifndef SYNTHESIS
    , .debug_retire_valid_o(retireValid), .debug_retire_o(retire), .performance_o(performance)
`endif
  );
  core_abi_memory instructions(.clk_i, .rst_ni, .flush_i(flush), .bus(imem), .observation_o(imemObservation));
  core_abi_memory data(.clk_i, .rst_ni, .flush_i(1'b0), .bus(dmem), .observation_o(dmemObservation));
  assign observation_o = imemObservation ^ dmemObservation ^ flush ^ invalidate
`ifndef SYNTHESIS
    ^ retireValid ^ (^retire) ^ (^performance)
`endif
    ;
endmodule
