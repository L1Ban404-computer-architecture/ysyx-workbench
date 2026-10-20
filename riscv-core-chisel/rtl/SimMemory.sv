// SPDX-License-Identifier: Apache-2.0
// Simulation-only DPI adapter. No processor logic is implemented here.
module chisel_mem_sim #(
  parameter bit IsDmem = 0,
  parameter int unsigned ResponseLatency = 1,
  parameter int unsigned MaxOutstanding = 1
)(
  input logic clk_i, rst_ni, flush_i,
  input logic req_valid,
  output logic req_ready,
  input logic [31:0] req_bits_addr,
  input logic req_bits_write,
  input logic [1:0] req_bits_size,
  input logic [31:0] req_bits_wdata,
  output logic rsp_valid,
  input logic rsp_ready,
  output logic [31:0] rsp_bits_rdata,
  output logic rsp_bits_error
);
`ifndef SYNTHESIS
  import "DPI-C" function void dpi_imem_read_sim(
    input int unsigned addr, output int unsigned rdata, output bit error);
  import "DPI-C" function void dpi_dmem_access_sim(
    input int unsigned addr, input bit write, input byte unsigned size,
    input int unsigned wdata, input byte unsigned wstrb,
    output int unsigned rdata, output bit error);
  localparam int Depth = MaxOutstanding > 0 ? MaxOutstanding : 1;
  localparam int IndexWidth = Depth > 1 ? $clog2(Depth) : 1;
  localparam int CountWidth = $clog2(Depth + 1);
  localparam int DelayWidth = ResponseLatency > 1 ? $clog2(ResponseLatency) : 1;
  typedef logic [IndexWidth-1:0] index_t;
  typedef struct packed {
    logic [31:0] data;
    logic error;
    logic [DelayWidth-1:0] delay_left;
  } response_t;
  response_t responses [Depth];
  index_t head, tail;
  logic [CountWidth-1:0] count;
  function automatic index_t next_index(input index_t i);
    return i == IndexWidth'(Depth-1) ? '0 : i + 1'b1;
  endfunction
  assign req_ready = flush_i || count < CountWidth'(Depth);
  assign rsp_valid = count != 0 && responses[head].delay_left == 0 && !flush_i;
  assign rsp_bits_rdata = responses[head].data;
  assign rsp_bits_error = responses[head].error;
  always_ff @(posedge clk_i) begin : memory_state
    int unsigned data;
    bit error;
    byte unsigned mask;
    if (!rst_ni) begin
      head <= '0;
      tail <= '0;
      count <= '0;
      for (int i = 0; i < Depth; i++) responses[i] <= '0;
    end else begin
      if (flush_i) begin
        head <= '0;
        tail <= req_valid && req_ready ? next_index('0) : '0;
        count <= CountWidth'(req_valid && req_ready);
      end else begin
        for (int i = 0; i < Depth; i++)
          if (responses[i].delay_left != 0)
            responses[i].delay_left <= responses[i].delay_left - 1'b1;
        if (rsp_valid && rsp_ready) head <= next_index(head);
        if (req_valid && req_ready) tail <= next_index(tail);
        case ({req_valid && req_ready, rsp_valid && rsp_ready})
          2'b10: count <= count + 1'b1;
          2'b01: count <= count - 1'b1;
          default: ;
        endcase
      end
      if (req_valid && req_ready) begin
        data = 0;
        error = 0;
        mask = req_bits_size == 0 ? 8'h01 << req_bits_addr[1:0] :
               req_bits_size == 1 ? 8'h03 << req_bits_addr[1:0] : 8'h0f;
        if (IsDmem)
          dpi_dmem_access_sim(req_bits_addr, req_bits_write, {6'b0,req_bits_size},
            req_bits_wdata, req_bits_write ? mask : 8'd0, data, error);
        else dpi_imem_read_sim(req_bits_addr, data, error);
        responses[flush_i ? index_t'(0) : tail] <= '{
          data: IsDmem && req_bits_write ? 32'd0 : data, error: error,
          delay_left: DelayWidth'(ResponseLatency > 0 ? ResponseLatency-1 : 0)};
      end
    end
  end
`else
  assign req_ready = 1'b0;
  assign rsp_valid = 1'b0;
  assign rsp_bits_rdata = '0;
  assign rsp_bits_error = 1'b0;
`endif
endmodule
