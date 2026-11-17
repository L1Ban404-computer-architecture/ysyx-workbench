// Flat, simulation-only CoreBus boundary for four-state execution.
module core_test_top (
  input logic clock, reset,
  output logic i_req_valid, input logic i_req_ready,
  output logic [31:0] i_addr,
  input logic i_rsp_valid, output logic i_rsp_ready,
  input logic [31:0] i_rdata, input logic i_error,
  output logic i_flush,
  output logic d_req_valid, input logic d_req_ready,
  output logic [31:0] d_addr, d_wdata,
  output logic d_write, output logic [1:0] d_size,
  input logic d_rsp_valid, output logic d_rsp_ready,
  input logic [31:0] d_rdata, input logic d_error,
  output logic retire_valid, output logic [31:0] retire_instr,
  output logic gpr_we, output logic [4:0] gpr_waddr,
  output logic [31:0] gpr_wdata
);
  core_bus_if imem();
  core_bus_if dmem();
  riscv_debug_pkg::retire_debug_payload_t retired;
  assign i_req_valid = imem.req_valid;
  assign imem.req_ready = i_req_ready;
  assign i_addr = imem.req_payload.addr;
  assign imem.rsp_valid = i_rsp_valid;
  assign imem.rsp_payload = '{rdata:i_rdata, error:i_error};
  assign i_rsp_ready = imem.rsp_ready;
  assign d_req_valid = dmem.req_valid;
  assign dmem.req_ready = d_req_ready;
  assign d_addr = dmem.req_payload.addr;
  assign d_wdata = dmem.req_payload.wdata;
  assign d_write = dmem.req_payload.write;
  assign d_size = dmem.req_payload.size;
  assign dmem.rsp_valid = d_rsp_valid;
  assign dmem.rsp_payload = '{rdata:d_rdata, error:d_error};
  assign d_rsp_ready = dmem.rsp_ready;
  assign retire_instr = retired.meta.instr;
  assign gpr_we = retired.gpr_we;
  assign gpr_waddr = retired.gpr_waddr;
  assign gpr_wdata = retired.gpr_wdata;
  riscv_core_impl core (
    .clk_i(clock), .rst_ni(!reset), .boot_pc_i(32'h80000000),
    .imem, .dmem, .imem_flush_o(i_flush), .imem_invalidate_o(),
    .imem_miss_allowed_o(), .debug_retire_valid_o(retire_valid),
    .debug_retire_o(retired), .performance_o()
  );
endmodule
