import "DPI-C" function int inst_read(input int raddr);

module InstReadBox (
  input [31:0] pc,
  input ren,
  output [31:0] inst
);
  assign inst = ren ? inst_read(pc) : 32'b0;
endmodule
