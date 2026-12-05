(* techmap_celltype = "$logic_not" *)
module export_logic_not #(
  parameter A_SIGNED = 0,
  parameter A_WIDTH = 1,
  parameter Y_WIDTH = 1
) (
  input [A_WIDTH-1:0] A,
  output [Y_WIDTH-1:0] Y
);
  wire _TECHMAP_FAIL_ = A_WIDTH == 1;
  assign Y = A == {A_WIDTH{1'b0}};
endmodule

(* techmap_celltype = "$sdffe" *)
module export_sdffe #(
  parameter WIDTH = 1,
  parameter CLK_POLARITY = 1,
  parameter EN_POLARITY = 1,
  parameter SRST_POLARITY = 1,
  parameter [WIDTH-1:0] SRST_VALUE = 0
) (
  input CLK, EN, SRST,
  input [WIDTH-1:0] D,
  output [WIDTH-1:0] Q
);
  wire resetting = SRST == SRST_POLARITY[0];
  wire updating = resetting | (EN == EN_POLARITY[0]);
  wire [WIDTH-1:0] next_data = (D & {WIDTH{!resetting}}) |
      (SRST_VALUE & {WIDTH{resetting}});
  \$dffe #(.WIDTH(WIDTH), .CLK_POLARITY(CLK_POLARITY), .EN_POLARITY(1))
      _TECHMAP_REPLACE_ (.CLK(CLK), .EN(updating), .D(next_data), .Q(Q));
endmodule

(* techmap_celltype = "$lt $le $gt $ge" *)
module export_compare #(
  parameter A_SIGNED = 0,
  parameter B_SIGNED = 0,
  parameter A_WIDTH = 1,
  parameter B_WIDTH = 1,
  parameter Y_WIDTH = 1,
  parameter _TECHMAP_CELLTYPE_ = ""
) (
  input [A_WIDTH-1:0] A,
  input [B_WIDTH-1:0] B,
  output [Y_WIDTH-1:0] Y
);
  wire _TECHMAP_FAIL_ = A_WIDTH == B_WIDTH;
  localparam W = A_WIDTH > B_WIDTH ? A_WIDTH : B_WIDTH;
  localparam SIGNED = A_SIGNED && B_SIGNED;
  wire [W-1:0] a_ext = {{(W-A_WIDTH){SIGNED ? A[A_WIDTH-1] : 1'b0}}, A};
  wire [W-1:0] b_ext = {{(W-B_WIDTH){SIGNED ? B[B_WIDTH-1] : 1'b0}}, B};

  generate
    if (SIGNED) begin : gen_signed
      if (_TECHMAP_CELLTYPE_ == "$lt") assign Y = $signed(a_ext) < $signed(b_ext);
      if (_TECHMAP_CELLTYPE_ == "$le") assign Y = $signed(a_ext) <= $signed(b_ext);
      if (_TECHMAP_CELLTYPE_ == "$gt") assign Y = $signed(a_ext) > $signed(b_ext);
      if (_TECHMAP_CELLTYPE_ == "$ge") assign Y = $signed(a_ext) >= $signed(b_ext);
    end else begin : gen_unsigned
      if (_TECHMAP_CELLTYPE_ == "$lt") assign Y = a_ext < b_ext;
      if (_TECHMAP_CELLTYPE_ == "$le") assign Y = a_ext <= b_ext;
      if (_TECHMAP_CELLTYPE_ == "$gt") assign Y = a_ext > b_ext;
      if (_TECHMAP_CELLTYPE_ == "$ge") assign Y = a_ext >= b_ext;
    end
  endgenerate
endmodule
