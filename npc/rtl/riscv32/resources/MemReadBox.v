import "DPI-C" function int mem_read(input int raddr);
module MemReadBox (
  input  [ 1:0] byteCon,
  input         ren,
  input  [31:0] addr,
  output [31:0] rdata,
  input         sign_sel
);
  wire [31:0] data_w;
  wire [15:0] data_h;
  wire [ 7:0] data_b;
  wire [31:0] data_h_u, data_b_u, data_h_s, data_b_s;
  assign data_w = ren ? mem_read(addr) : 32'b0;
  assign data_h = (addr[1] == 1'b0) ? data_w[15:0] : data_w[31:16];
  assign data_b = (addr[1:0] == 2'b00) ? data_w[7:0] : (addr[1:0] == 2'b01) ?
    data_w[15:8] : (addr[1:0] == 2'b10) ? data_w[23:16] : data_w[31:24];
  assign data_h_u = {16'b0, data_h};
  assign data_b_u = {24'b0, data_b};
  assign data_h_s = {{16{data_h[15]}}, data_h};
  assign data_b_s = {{24{data_b[7]}}, data_b};
  assign rdata = (byteCon == 2'b10) ? data_w : (byteCon == 2'b01) ?
    (sign_sel ? data_h_s : data_h_u) : (sign_sel ? data_b_s : data_b_u);
endmodule

module InstReadBox (
  input [31:0] pc,
  input ren,
  output [31:0] inst
);
  assign inst = ren ? mem_read(pc) : 32'b0;
endmodule
