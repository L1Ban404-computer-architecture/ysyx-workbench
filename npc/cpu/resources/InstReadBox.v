import "DPI-C" function int mem_read(input int raddr);
module InstReadBox (
  input  [31:0] pc,
  output [31:0] inst
);
  assign inst = mem_read(pc);
endmodule
