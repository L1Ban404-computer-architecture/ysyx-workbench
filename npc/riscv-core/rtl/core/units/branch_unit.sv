// 组合计算分支方向、实际目标和预测目标匹配；握手、异常和事件由 EX 处理。
module branch_unit
  import riscv_core_pkg::*;
(
  input branch_op_e branch_op_i,
  input word_t alu_target_i,
  input word_t rs1_value_i,
  input word_t rs2_value_i,
  input pc_t predicted_target_i,

  output logic taken_o,
  output pc_t target_pc_o,
  output logic target_match_o
);

  logic equal, unsigned_less, signed_less;

  assign equal = rs1_value_i == rs2_value_i;
  assign unsigned_less = rs1_value_i < rs2_value_i;
  assign signed_less = (rs1_value_i[XLen-1] != rs2_value_i[XLen-1]) ?
      rs1_value_i[XLen-1] : unsigned_less;

  always_comb begin
    taken_o = 1'b0;
    case (branch_op_i)
      BR_JAL, BR_JALR: taken_o = 1'b1;
      BR_BEQ: taken_o = equal;
      BR_BNE: taken_o = !equal;
      BR_BLT: taken_o = signed_less;
      BR_BGE: taken_o = !signed_less;
      BR_BLTU: taken_o = unsigned_less;
      BR_BGEU: taken_o = !unsigned_less;
      default: ;
    endcase
  end

  // JALR 清除最低位后，EX 仍须检查 IALIGN=32 的两位对齐要求。
  assign target_pc_o = (branch_op_i == BR_JALR) ? (alu_target_i & word_t'(~1)) : alu_target_i;

  // BTB 只训练直接跳转。JALR 令匹配信号为零，由 EX 使用实际目标改道。
  assign target_match_o = (branch_op_i != BR_JALR) &&
      (predicted_target_i == alu_target_i);

endmodule
