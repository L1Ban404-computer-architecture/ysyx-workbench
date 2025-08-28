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
