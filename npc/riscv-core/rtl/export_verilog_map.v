// Copyright (c) 2026
// SPDX-License-Identifier: Apache-2.0

// 仅供 export_verilog.ys 的 techmap 使用，不属于 CPU 源文件列表。
// 将 !vector 显式写为与等宽零常量比较；保持四态逻辑和字级结构。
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

// The CI Yosys clockgate pass removes SDFFE enables without including the
// higher-priority synchronous reset in the gate enable. Publish that reset as
// data masking plus an explicit (reset | enable), so a gated clock can reset
// the register even when its functional enable is low. Keep this in the export
// adapter; the source RTL retains its original synchronous-reset structure.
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

// 按 RTLIL 规则将比较两端扩展到相同宽度：两端均 signed 才符号扩展。
// 等宽比较不再映射，避免递归；保留 <、<=、>、>= 表达式供下游综合。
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
