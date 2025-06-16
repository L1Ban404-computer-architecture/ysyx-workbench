module seg(
  input [3:0] data,
  input dot,
  output [7:0] led
);
assign led[0] = ~dot;
// 定义 16 个 7 段数码管编码 (共阳极, 忽略DP)
wire [6:0] digital [15:0];
// 用连续赋值方式初始化每个元素
assign digital[ 0] = 7'b1000000; // 0
assign digital[ 1] = 7'b1111001; // 1
assign digital[ 2] = 7'b0100100; // 2
assign digital[ 3] = 7'b0110000; // 3
assign digital[ 4] = 7'b0011001; // 4
assign digital[ 5] = 7'b0010010; // 5
assign digital[ 6] = 7'b0000010; // 6
assign digital[ 7] = 7'b1111000; // 7
assign digital[ 8] = 7'b0000000; // 8
assign digital[ 9] = 7'b0010000; // 9
assign digital[10] = 7'b0001000; // A
assign digital[11] = 7'b0000011; // B
assign digital[12] = 7'b1000110; // C
assign digital[13] = 7'b0100001; // D
assign digital[14] = 7'b0000110; // E
assign digital[15] = 7'b0001110; // F

wire [11*16-1:0] lut;
genvar i;
generate
  for (i = 0; i < 16; i = i + 1) begin : lut_init
    assign lut[i*11+3  : i*11]   = i[3:0];       // 低 4 位存 hex 值
    assign lut[i*11+10 : i*11+4] = digital[i];   // 高 7 位存段码
  end
endgenerate

assign led[7:1] = digital[5];
// MuxKey #(16,4,7) mux(
//   led[7:1],
//   data,
//   lut
// );

endmodule
