// SPDX-License-Identifier: Apache-2.0
// Compile this unchanged against both declarations to compare external type layouts.
module abi_probe;
  import riscv_bus_pkg::*;
  import riscv_core_pkg::*;
  import riscv_debug_pkg::*;
  core_bus_if bus();
  core_bus_if #(.AddrWidth(16), .DataWidth(64)) wide();
  core_bus_if split();
  logic splitObservation;
  abi_request_master requestMaster(split);
  abi_request_slave requestSlave(split);
  abi_response_source responseSource(split);
  abi_bus_monitor monitor(split, splitObservation);
  assign split.rsp_ready = 1'b1;
  retire_debug_payload_t retire;
  performance_debug_payload_t performance;
  bus_debug_payload_t handshake;
  initial begin
    bus.req_payload = '{addr:32'h12345678, write:1'b1, size:CORE_BUS_SIZE_HALF, wdata:32'h9abcdef0};
    bus.rsp_payload = '{rdata:32'h12345678, error:1'b1};
    wide.req_payload = '{addr:16'h1234, write:1'b1, size:CORE_BUS_SIZE_DWORD, wdata:64'h0123456789abcdef};
    wide.rsp_payload = '{rdata:64'h123456789abcdef0, error:1'b1};
    handshake = '{req_valid:1'b1, req_ready:1'b0, rsp_valid:1'b1, rsp_ready:1'b0};
    retire = '0;
    retire.meta.pc = 32'h01234567;
    retire.meta.instr = 32'h89abcdef;
    retire.meta.instid = 64'h123456789abcdef0;
    retire.gpr_we = 1'b1;
    retire.gpr_waddr = 5'h17;
    retire.gpr_wdata = 32'h31415926;
    retire.mem = '{mem_op:RETIRE_MEM_WRITE, mem_size:MEM_SIZE_HALF,
      mem_addr:32'h27182818, mem_data:32'habcd0123};
    retire.redirect = '{valid:1'b1, target_pc:32'h87654321};
    retire.csr = '{mstatus:32'h01234567, mtvec:32'h89abcdef, mepc:32'h13579bdf,
      mcause:32'h2468ace0, mtval:32'hdeadbeef};
    performance = '0;
    performance.cycle_count = 64'h0123456789abcdef;
    performance.instret_count = 64'h3141592653589793;
    performance.redirect_count = 64'h2718281828459045;
    performance.if_local_stall_cycle_count = 64'h123456789abcdef0;
    for (int i = 0; i < PerfClassCount; i++) begin
      performance.classes[i] = '{instret_count:64'(i + 1), id_local_stall_cycle_count:64'(i + 11),
        ex_local_stall_cycle_count:64'(i + 21), mem_local_stall_cycle_count:64'(i + 31),
        wb_local_stall_cycle_count:64'(i + 41)};
    end
    performance.imem = '{response_count:64'h01234567, latency_cycle_sum:64'h89abcdef,
      request_stall_cycle_count:64'h98765432, response_stall_cycle_count:64'h10fedcba};
    performance.dmem = '{response_count:64'h76543210, latency_cycle_sum:64'hfedcba98,
      request_stall_cycle_count:64'h01234567, response_stall_cycle_count:64'h89abcdef};
    $display("ABI constants %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d %0d",
      XLen, ILen, RegAddrW, PerfClassCount, ICACHE_AXI_ID, MEM_AXI_ID, AXI4_RESP_OKAY,
      AXI4_BURST_INCR, AXI4_BURST_WRAP, CORE_BUS_SIZE_BYTE, CORE_BUS_SIZE_HALF,
      CORE_BUS_SIZE_WORD, CORE_BUS_SIZE_DWORD, RETIRE_MEM_NONE, RETIRE_MEM_READ, RETIRE_MEM_WRITE);
    $display("ABI mem_size %0d %0d %0d", MEM_SIZE_BYTE, MEM_SIZE_HALF, MEM_SIZE_WORD);
    $display("ABI request %0d %h", $bits(bus.req_payload), bus.req_payload);
    $display("ABI response %0d %h", $bits(bus.rsp_payload), bus.rsp_payload);
    $display("ABI wide_request %0d %h", $bits(wide.req_payload), wide.req_payload);
    $display("ABI wide_response %0d %h", $bits(wide.rsp_payload), wide.rsp_payload);
    $display("ABI handshake %0d %h", $bits(handshake), handshake);
    $display("ABI retire %0d %h", $bits(retire), retire);
    $display("ABI performance %0d %h", $bits(performance), performance);
    $finish;
  end
endmodule
