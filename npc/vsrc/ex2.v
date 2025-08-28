module ex2 (
  input clk,
  input [7:0] sw,
  output [7:0] seg0,
  output [3:0] ledr
);
  encoder ENCODER1 (
    sw,
    ledr[3:1],
    ledr[0]
  );
  seg SEG0 (
    {1'b0, ledr[3:1]},
    1'b0,
    seg0
  );
endmodule
