module top(
  input clk,
  input [9:0] sw,
  output [7:0] seg0
);
seg SEG0(
  4'b0101,
  1'b0,
  seg0
);
endmodule
