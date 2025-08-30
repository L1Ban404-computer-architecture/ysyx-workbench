// 基于PS2协议的键盘驱动模块
// 在ps2_clk时钟下读取键盘信息
// 对键盘信息解码
// 支持数字键盘1-5，按下按键时对应编码led灯会发光


module ex7 (
  input nothing,
  input ps2_clk,
  input btn,
  input ps2_data,
  output reg [4:0] ledr
);

  wire [7:0] d_parallel;
  wire valid;

  ps2_keyboard_my i0 (
    .rst(btn),
    .clk(ps2_clk),
    .d_serial(ps2_data),
    .data(d_parallel),
    .ready(valid)
  );

  wire [8*5-1:0] key_lut = {8'h2E, 8'h25, 8'h26, 8'h1E, 8'h16};  // 按键查找表
  keyboard2key i1 (
    .rst(btn),
    .en(valid),
    .clk(ps2_clk),
    .din(d_parallel),
    .key_lut(key_lut),
    .key(ledr)
  );

endmodule
