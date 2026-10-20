// SPDX-License-Identifier: Apache-2.0
module abi_request_master(core_bus_if.req_master bus);
  assign bus.req_valid = 1'b1;
  assign bus.req_payload = '{addr:32'h80000000, write:1'b0,
    size:riscv_bus_pkg::CORE_BUS_SIZE_WORD, wdata:32'b0};
endmodule

module abi_request_slave(core_bus_if.req_slave bus);
  assign bus.req_ready = 1'b1;
endmodule

module abi_response_source(core_bus_if.rsp_source bus);
  assign bus.rsp_valid = 1'b1;
  assign bus.rsp_payload = '{rdata:32'h00000013, error:1'b0};
endmodule

module abi_bus_monitor(core_bus_if.monitor bus, output logic observation_o);
  assign observation_o = ^{bus.req_valid, bus.req_ready, bus.req_payload,
    bus.rsp_valid, bus.rsp_ready, bus.rsp_payload, bus.req_fire, bus.rsp_fire};
endmodule
