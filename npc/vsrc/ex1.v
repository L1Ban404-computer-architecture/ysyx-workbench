// 基于选择器模板的2位四选一选择器
// sw[1:0]为选择器的控制端
// sw[9:2]为选择器的数据端
// ledr[1:0]为选择器的输出端
module ex1 (
  input clk,
  input [9:0] sw,
  output [1:0] ledr
);
  MuxKey #(4, 2, 2) i0 (
    .out(ledr[1:0]),
    .key(sw[1:0]),
    .lut({2'b00, sw[3:2], 2'b01, sw[5:4], 2'b10, sw[7:6], 2'b11, sw[9:8]})
  );
endmodule
