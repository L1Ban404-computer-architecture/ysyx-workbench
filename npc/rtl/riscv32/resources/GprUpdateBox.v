module GprUpdateBox (
  input clock,
  input [31:0] regs_0,
  input [31:0] regs_1,
  input [31:0] regs_2,
  input [31:0] regs_3,
  input [31:0] regs_4,
  input [31:0] regs_5,
  input [31:0] regs_6,
  input [31:0] regs_7,
  input [31:0] regs_8,
  input [31:0] regs_9,
  input [31:0] regs_10,
  input [31:0] regs_11,
  input [31:0] regs_12,
  input [31:0] regs_13,
  input [31:0] regs_14,
  input [31:0] regs_15,
  input [31:0] regs_16,
  input [31:0] regs_17,
  input [31:0] regs_18,
  input [31:0] regs_19,
  input [31:0] regs_20,
  input [31:0] regs_21,
  input [31:0] regs_22,
  input [31:0] regs_23,
  input [31:0] regs_24,
  input [31:0] regs_25,
  input [31:0] regs_26,
  input [31:0] regs_27,
  input [31:0] regs_28,
  input [31:0] regs_29,
  input [31:0] regs_30,
  input [31:0] regs_31
);

  import "DPI-C" function void cpu_gpr_update(input int regs[]);

  always @(posedge clock) begin
    automatic int regs_array[32];
    regs_array[0]  = regs_0;
    regs_array[1]  = regs_1;
    regs_array[2]  = regs_2;
    regs_array[3]  = regs_3;
    regs_array[4]  = regs_4;
    regs_array[5]  = regs_5;
    regs_array[6]  = regs_6;
    regs_array[7]  = regs_7;
    regs_array[8]  = regs_8;
    regs_array[9]  = regs_9;
    regs_array[10] = regs_10;
    regs_array[11] = regs_11;
    regs_array[12] = regs_12;
    regs_array[13] = regs_13;
    regs_array[14] = regs_14;
    regs_array[15] = regs_15;
    regs_array[16] = regs_16;
    regs_array[17] = regs_17;
    regs_array[18] = regs_18;
    regs_array[19] = regs_19;
    regs_array[20] = regs_20;
    regs_array[21] = regs_21;
    regs_array[22] = regs_22;
    regs_array[23] = regs_23;
    regs_array[24] = regs_24;
    regs_array[25] = regs_25;
    regs_array[26] = regs_26;
    regs_array[27] = regs_27;
    regs_array[28] = regs_28;
    regs_array[29] = regs_29;
    regs_array[30] = regs_30;
    regs_array[31] = regs_31;
    cpu_gpr_update(regs_array);
  end

endmodule


