// 4位带符号位的 补码 ALU
// sw[10:8]表示alu工作状态
// sw[7:4]表示数据a
// sw[3:0]表示数据b
// 工作状态列表如下：
// ┌──────────┬────────┬─────────────────────────────┐
// │ 功能选择  │ 功能    │ 操作                        │
// ├──────────┼────────┼─────────────────────────────┤
// │   000    │ 加法   │ A + B                       │
// │   001    │ 减法   │ A - B                       │
// │   010    │ 取反   │ Not A                       │
// │   011    │ 与     │ A and B                     │
// │   100    │ 或     │ A or B                      │
// │   101    │ 异或   │ A xor B                     │
// │   110    │ 比较大小 │ If A < B then out=1; else 0 │
// │   111    │ 判断相等 │ If A == B then out=1; else 0│
// └──────────┴────────┴─────────────────────────────┘
// 三个有符号数据a,b,result从左到右依次显示在6个数码管上，每个数据占2个数码管

module ex3 (
  input clk,
  input [10:0] sw,
  output [7:0] seg0,
  output [7:0] seg1,
  output [7:0] seg2,
  output [7:0] seg3,
  output [7:0] seg4,
  output [7:0] seg5
);
  wire [3:0] result;
  alu alu0 (
    sw[10:8],
    sw[7:4],
    sw[3:0],
    result
  );

  seg_complement sega (
    {sw[7], sw[7:4]},
    {seg5, seg4}
  );
  seg_complement segb (
    {sw[3], sw[3:0]},
    {seg3, seg2}
  );
  seg_complement segres (
    {result[3], result[3:0]},
    {seg1, seg0}
  );
endmodule
