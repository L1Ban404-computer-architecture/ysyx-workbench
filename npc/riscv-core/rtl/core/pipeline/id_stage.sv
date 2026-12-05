module id_stage
  import riscv_core_pkg::*;
(

  if_id_if.consumer if_id,
  id_ex_if.producer result,
  output reg_addr_payload_t source_regs_o,
  gpr_read_if.requester gpr_read
`ifndef SYNTHESIS
  , output riscv_debug_pkg::stage_debug_payload_t debug_o
`endif
);

  decode_result_t decoded;
  word_t immediate;

  decoder u_decoder (
    .instr_i(if_id.payload.meta.instr),
    .decode_o(decoded)
);

  imm_gen u_imm_gen (
    .instr_i(if_id.payload.meta.instr),
    .imm_o(immediate)
);

  assign gpr_read.rs1_addr = decoded.reg_addr.rs1_addr;
  assign gpr_read.rs2_addr = decoded.reg_addr.rs2_addr;
  assign source_regs_o = decoded.reg_addr;

  always_comb begin
    result.payload = '0;
    result.payload.pc = if_id.payload.meta.pc;
    result.payload.gpr = decoded.gpr;
    result.payload.prediction = if_id.payload.meta.prediction;
    result.payload.exec_data = '{
      rs1_value: gpr_read.rs1_value, rs2_value: gpr_read.rs2_value, imm: immediate
    };
    result.payload.ctrl = decoded.ctrl;
    result.payload.commit = decoded.commit;

    if (if_id.payload.exception.valid) begin
      result.payload.exception = if_id.payload.exception;
      result.payload.exec_data.imm = if_id.payload.meta.pc;
    end else if (decoded.illegal) begin
      result.payload.exception = '{valid: 1'b1, cause: EXC_ILLEGAL_INSTR};
      result.payload.exec_data.imm = if_id.payload.meta.instr;
    end else if (decoded.system_op inside {SYS_ECALL, SYS_EBREAK}) begin
      result.payload.exception = '{valid: 1'b1,
          cause: (decoded.system_op == SYS_ECALL) ? EXC_ECALL_M : EXC_BREAKPOINT};
      result.payload.exec_data.imm = '0;
    end

    if (result.payload.exception.valid || (decoded.gpr.addr == ZeroReg))
      result.payload.gpr = '0;
  end

  assign if_id.ready = result.ready;
  assign result.valid = if_id.valid;

`ifndef SYNTHESIS
  assign debug_o = '{valid: if_id.valid, ready: if_id.ready};
`endif

endmodule
