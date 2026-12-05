module ex_stage
  import riscv_core_pkg::*;
(
  id_ex_if.consumer id_ex,
  redirect_if.producer redirect,
  branch_update_if.producer branch_update,
  ex_mem_if.producer result
`ifndef SYNTHESIS
  , output riscv_debug_pkg::execute_debug_payload_t debug_o
`endif
);

  word_t operand_a, operand_b;
  word_t alu_result, address, execution_value, commit_value;
  logic branch_taken, branch_target_match;
  logic data_misaligned;
  exception_payload_t exception;
  pc_t branch_target, pc_plus4, predicted_target_pc;

  assign id_ex.ready = result.ready;
  assign result.valid = id_ex.valid;
  assign pc_plus4 = id_ex.payload.pc + pc_t'(4);

  assign predicted_target_pc = btb_target_pc(id_ex.payload.pc, id_ex.payload.prediction.target);

  assign operand_a = id_ex.payload.ctrl.op_a_is_pc ?
      id_ex.payload.pc : id_ex.payload.exec_data.rs1_value;
  assign operand_b = (id_ex.payload.ctrl.op_b_sel == OP_B_IMM) ?
      id_ex.payload.exec_data.imm : id_ex.payload.exec_data.rs2_value;

  alu u_alu (
    .op_i(id_ex.payload.ctrl.alu_op),
    .operand_a_i(operand_a),
    .operand_b_i(operand_b),
    .result_o(alu_result),

    .sum_o(address)
);

  branch_unit u_branch_unit (
    .branch_op_i(id_ex.payload.ctrl.branch_op),
    .alu_target_i(address),
    .rs1_value_i(id_ex.payload.exec_data.rs1_value),
    .rs2_value_i(id_ex.payload.exec_data.rs2_value),
    .predicted_target_i(predicted_target_pc),
    .taken_o(branch_taken),
    .target_pc_o(branch_target),
    .target_match_o(branch_target_match)
);

  assign execution_value = id_ex.payload.ctrl.link_pc4 ? pc_plus4 : alu_result;

  always_comb begin
    case (id_ex.payload.ctrl.mem_size)
      MEM_SIZE_BYTE: data_misaligned = 1'b0;
      MEM_SIZE_HALF: data_misaligned = address[0];
      MEM_SIZE_WORD: data_misaligned = |address[1:0];
      default: data_misaligned = 1'b1;
    endcase

    exception = id_ex.payload.exception;
    commit_value = execution_value;
    if (exception.valid) begin
      commit_value = id_ex.payload.exec_data.imm;
    end else if (branch_taken && (branch_target[1:0] != 2'b00)) begin
      exception = '{valid: 1'b1, cause: EXC_INST_ADDR_MISALIGNED};
      commit_value = branch_target;
    end else if ((id_ex.payload.ctrl.mem_cmd != MEM_NONE) && data_misaligned) begin
      exception = '{valid: 1'b1, cause: (id_ex.payload.ctrl.mem_cmd == MEM_STORE) ?
          EXC_STORE_ADDR_MISALIGNED : EXC_LOAD_ADDR_MISALIGNED};
      commit_value = address;
    end

    result.payload = '{
      commit_ctx: '{
        pc: id_ex.payload.pc,
        gpr: id_ex.payload.gpr,
        value: commit_value,
        exception: exception,
        commit: id_ex.payload.commit
      },

      mem_req: '{
        valid: (id_ex.payload.ctrl.mem_cmd != MEM_NONE) && !exception.valid,
        write: id_ex.payload.ctrl.mem_cmd == MEM_STORE,
        size: id_ex.payload.ctrl.mem_size,
        sign_ext: id_ex.payload.ctrl.mem_sign_ext,
        wdata: id_ex.payload.exec_data.rs2_value
      }
    };
    if (exception.valid) result.payload.commit_ctx.gpr = '0;
  end

  assign redirect.valid = id_ex.fire && !exception.valid &&
      !id_ex.payload.commit.fence_i &&
      ((id_ex.payload.prediction.taken != branch_taken) ||
       (branch_taken && !branch_target_match));
  assign redirect.payload = '{
    target_pc: branch_taken ? branch_target : pc_plus4,
    imem_invalidate: 1'b0
  };

  assign branch_update.valid = id_ex.fire && !id_ex.payload.exception.valid &&
      !(branch_taken && (address[1:0] != 2'b00)) &&
      (id_ex.payload.ctrl.branch_op inside
          {BR_BEQ, BR_BNE, BR_BLT, BR_BGE, BR_BLTU, BR_BGEU, BR_JAL});
  assign branch_update.payload = '{
    tag: btb_tag_t'(id_ex.payload.pc >> 2),
    target: address[BtbTargetWidth-1:1],
    is_jal: id_ex.payload.ctrl.branch_op == BR_JAL,
    taken: branch_taken
  };

`ifndef SYNTHESIS
  assign debug_o = '{
    valid: result.valid, ready: result.ready,
    redirect: redirect.valid,
    branch: '{valid: id_ex.fire && branch_taken && !exception.valid &&
                      (branch_target != pc_plus4),
              target_pc: branch_target}
  };
`endif

endmodule
