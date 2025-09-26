import "DPI-C" function int mem_read(input int raddr);
module MemReadBox (
  input [1:0] byte_sel,
  input byte_sign,
  input [31:0] inst_addr,
  output [31:0] inst_data,
  input [31:0] data_addr,
  output [31:0] data_rdata
);
  // read inst
  assign inst_data = mem_read(inst_addr);
  // read data
  wire [ 7:0] data_b;
  wire [15:0] data_h;
  wire [31:0] data_w;
  wire [31:0] data_b_s, data_h_s;
  wire [31:0] data_b_u, data_h_u;
  assign data_w = mem_read(data_addr);
  assign data_h = (data_addr[1] == 1'b0) ? data_w[15:0] : data_w[31:16];
  assign data_b = (data_addr[1:0] == 2'b00) ? data_w[7:0] : (data_addr[1:0] == 2'b01) ?
    data_w[15:8] : (data_addr[1:0] == 2'b10) ? data_w[23:16] : data_w[31:24];
  assign data_h_s = {{16{data_h[15]}}, data_h};
  assign data_b_s = {{24{data_b[7]}}, data_b};
  assign data_h_u = {16'b0, data_h};
  assign data_b_u = {24'b0, data_b};
  assign data_rdata = (byte_sel == 2'b00) ? (byte_sign ? data_b_s : data_b_u) :
    (byte_sel == 2'b01) ? (byte_sign ? data_h_s : data_h_u) : data_w;
endmodule
