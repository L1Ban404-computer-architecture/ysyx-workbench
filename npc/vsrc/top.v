module top(
  input clk,
  input [9:0] sw,
  output [1:0] ledr
);
  MuxKey #(4,2,2) mux42(
    ledr,
    sw[1:0],
    {
      2'b00, sw[3:2],
      2'b01, sw[5:4],
      2'b10, sw[7:6],
      2'b11, sw[9:8]
    }
  );
endmodule
