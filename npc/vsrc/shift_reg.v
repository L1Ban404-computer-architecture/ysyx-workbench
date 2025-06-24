module shift_reg (
    input clk,
    input [2:0] state,
    input [7:0] d_set,
    input d_serial,
    output [7:0] dout
);
  reg [7:0] reg_new;
  reg [7:0] reg_now;

  assign dout = reg_now;

  always @(*) begin
    case (state)
      3'b000:  reg_new = 8'b0;
      3'b001:  reg_new = d_set;
      3'b010:  reg_new = {1'b0, reg_now[7:1]};
      3'b011:  reg_new = {reg_now[6:0], 1'b0};
      3'b100:  reg_new = {reg_now[7], reg_now[7:1]};
      3'b101:  reg_new = {d_serial, reg_now[7:1]};
      3'b110:  reg_new = {reg_now[0], reg_now[7:1]};
      3'b111:  reg_new = {reg_now[6:0], reg_now[7]};
      default: reg_new = 8'b0;
    endcase
  end

  always @(posedge clk) begin
    reg_now <= reg_new;
  end
endmodule


module barrel_shifter (
    input  [7:0] din,
    input  [2:0] shamt,
    input        l_r,
    input        a_l,
    output [7:0] dout
);
  wire repair;
  wire [7:0] stage0, stage1, stage2, stage3;

  assign repair = (a_l) ? din[7] : 0;
  assign stage0 = din;
  assign stage1 = (shamt[0] == 0) ? stage0 :
                  (l_r == 0) ? (stage0 << 1) :
                  (a_l ? {{1{repair}}, stage0[7:1]} : {1'b0, stage0[7:1]});
  assign stage2 = (shamt[1] == 0) ? stage1 :
                  (l_r == 0) ? (stage1 << 2) :
                  (a_l ? {{2{repair}}, stage1[7:2]} : {2'b00, stage1[7:2]});
  assign stage3 = (shamt[2] == 0) ? stage2 :
                  (l_r == 0) ? (stage2 << 4) :
                  (a_l ? {{4{repair}}, stage2[7:4]} : {4'b0000, stage2[7:4]});
  assign dout = stage3;
endmodule


module lfsr (
    input clk,
    input rst,
    input [7:0] d_set,
    output [7:0] dout
);
  reg [2:0] state;
  always @(posedge clk) begin
    if (rst) begin
      state <= 3'b001;
    end else begin
      state <= 3'b101;
    end
  end

  wire d_serial;
  assign d_serial = ^dout[4:0];

  shift_reg i0 (
      clk,
      state,
      d_set,
      d_serial,
      dout
  );
endmodule
