module seg (
    input [3:0] data,
    input dot,
    output [7:0] led
);
  assign led[0] = ~dot;
  // 定义 16 个 7 段数码管编码 (共阳极, 忽略DP)
  wire [6:0] digital[15:0];
  // 用连续赋值方式初始化每个元素
  assign digital[0]  = 7'b0000001;
  assign digital[1]  = 7'b1001111;
  assign digital[2]  = 7'b0010010;
  assign digital[3]  = 7'b0000110;
  assign digital[4]  = 7'b1001100;
  assign digital[5]  = 7'b0100100;
  assign digital[6]  = 7'b0100000;
  assign digital[7]  = 7'b0001111;
  assign digital[8]  = 7'b0000000;
  assign digital[9]  = 7'b0000100;
  assign digital[10] = 7'b0001000;
  assign digital[11] = 7'b1100000;
  assign digital[12] = 7'b0110001;
  assign digital[13] = 7'b1000010;
  assign digital[14] = 7'b0110000;
  assign digital[15] = 7'b0111000;
  wire [11*16-1:0] lut;
  genvar i;
  generate
    for (i = 0; i < 16; i = i + 1) begin : lut_init
      assign lut[i*11+6 : i*11]    = digital[i];  // 低 4 位存 hex 值
      assign lut[i*11+10 : i*11+7] = i[3:0];  // 高 7 位存段码
    end
  endgenerate

  MuxKey #(16, 4, 7) mux (
      led[7:1],
      data[3:0],
      lut
  );
endmodule

module seg_complement (
    input  [ 4:0] data,
    output [15:0] led
);
  wire sign;
  wire [3:0] abs;
  wire [3:0] t;

  assign sign = data[4];
  assign t = {4{sign}} ^ data[3:0];
  assign abs = t + {3'b0, sign};

  assign led[15:8] = sign ? 8'b11111101 : 8'b11111111;
  seg i0 (
      abs,
      1'b0,
      led[7:0]
  );
endmodule
