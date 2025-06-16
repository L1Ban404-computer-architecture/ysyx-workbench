module top(
  input clk,
  input [9:0] sw,
  output [7:0] seg0
);
//seg SEG0(
//  4'd5,
//  1'b0,
//  seg0
//);
assign seg0 = 8'b00000000;
endmodule
