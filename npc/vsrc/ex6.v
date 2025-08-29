// 系统具有三个状态，对应三个功能，每个时钟周期更新一次，新状态取决于按下的按钮
// nothing仅用于生成fst文件，为便于观察现象，clk频率较低，显示波形会报错
/*移位寄存器*/
// BTNL对应该状态
// 寄存器每个clk周期移位一次
// sw[12:10]决定了寄存器的工作模式，规则如下：
// ┌──────────┬─────────────────────────────────────────┐
// │ 控制位    │ 工作方式                                 │
// ├──────────┼─────────────────────────────────────────┤
// │   000    │ 清0                                     │
// │   001    │ 置数                                    │
// │   010    │ 逻辑右移                                 │
// │   011    │ 逻辑左移                                 │
// │   100    │ 算术右移                                 │
// │   101    │ 左端串行输入1位值，并行输出8位值            │
// │   110    │ 循环右移                                 │
// │   111    │ 循环左移                                 │
// └──────────┴──────────────────────────────────────────┘
// sw[7:0]为置数状态下输入的数据
// sw[9]为左端串行输入1位值状态下输入的串行数据
/*桶形移位器*/
// BTNC对应该状态
// sw[7:0]为输入数据
// sw[8]决定是否为算数移位
// sw[9]决定移位方向
// sw[12:10]决定移位位数
/*LFSR随机数生成器*/
// sw[7:0]为输入数据
// sw[8]为复位信号
// 每个clk周期刷新随机数

module ex6 (
  input clk,
  input nothing,
  input [2:0] btn,
  input [12:0] sw,
  output [7:0] ledr,
  output [7:0] seg0,
  output [7:0] seg1
);
  wire [7:0] dout0, dout1, dout2;
  wire [7:0] dout;
  reg  [2:0] state;

  shift_reg r0 (
    .clk     (clk),
    .state   (sw[12:10]),
    .d_set   (sw[7:0]),
    .d_serial(sw[9]),
    .dout    (dout0)
  );
  barrel_shifter r1 (
    .din  (sw[7:0]),
    .shamt(sw[12:10]),
    .l_r  (sw[9]),
    .a_l  (sw[8]),
    .dout (dout1)
  );
  lfsr r2 (
    .clk  (clk),
    .rst  (sw[8]),
    .d_set(sw[7:0]),
    .dout (dout2)
  );

  always @(posedge clk) begin
    if (|btn) state <= btn;
    else state <= state;
  end
  assign dout = {8{state[0]}} & dout0 | {8{state[1]}} & dout1 | {8{state[2]}} & dout2;
  assign ledr = dout;
  seg s0 (
    .data(dout[3:0]),
    .dot (1'b0),
    .led (seg0)
  );
  seg s1 (
    .data(dout[7:4]),
    .dot (1'b0),
    .led (seg1)
  );
endmodule
