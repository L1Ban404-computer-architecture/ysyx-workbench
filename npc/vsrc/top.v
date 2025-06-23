module top (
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
