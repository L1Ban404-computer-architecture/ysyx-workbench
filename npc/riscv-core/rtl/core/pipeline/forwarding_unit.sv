module forwarding_unit
  import riscv_core_pkg::*;
(

  input reg_addr_payload_t source_regs_i,
  id_ex_if.consumer decoded,

  id_ex_if.monitor id_ex,
  ex_mem_if.monitor ex_result,
  ex_mem_if.monitor ex_mem,
  mem_wb_if.monitor mem_result,
  gpr_write_if.monitor wb,

  id_ex_if.producer result
);

  typedef struct packed {
    word_t value;
    logic stall;
  } forward_result_t;

  typedef struct packed {
    logic valid;
    logic ready;
    reg_addr_t addr;
    word_t value;
  } forward_candidate_t;

  forward_result_t rs1_result, rs2_result;
  logic source_stall;
  forward_candidate_t ex_candidate, mem_candidate, wb_candidate;

  always_comb begin

    ex_candidate.valid = id_ex.valid && !id_ex.payload.exception.valid &&
        id_ex.payload.gpr.write;
    ex_candidate.addr = id_ex.payload.gpr.addr;
    ex_candidate.ready = ex_result.valid && ex_result.payload.commit_ctx.gpr.write &&
        ex_result.payload.commit_ctx.gpr.ready;
    ex_candidate.value = ex_result.payload.commit_ctx.value;

    mem_candidate.valid = ex_mem.valid && ex_mem.payload.commit_ctx.gpr.write;
    mem_candidate.addr = ex_mem.payload.commit_ctx.gpr.addr;
    mem_candidate.ready = mem_result.valid && mem_result.payload.gpr.write &&
        mem_result.payload.gpr.ready;
    mem_candidate.value = mem_result.payload.value;

    wb_candidate = '{valid: wb.valid, ready: wb.valid,
                     addr: wb.payload.rd_addr, value: wb.payload.wdata};
  end

  function automatic forward_result_t resolve_source(
    input logic used,
    input reg_addr_t addr,
    input word_t base_value,
    input forward_candidate_t ex_candidate,
    input forward_candidate_t mem_candidate,
    input forward_candidate_t wb_candidate
);
    forward_candidate_t candidate;
    forward_result_t result;

    candidate = '0;
    if (ex_candidate.valid && (ex_candidate.addr == addr))
      candidate = ex_candidate;
    else if (mem_candidate.valid && (mem_candidate.addr == addr))
      candidate = mem_candidate;
    else if (wb_candidate.valid && (wb_candidate.addr == addr))
      candidate = wb_candidate;

    result = '{value: used ? base_value : '0, stall: 1'b0};
    if (used && (addr != ZeroReg) && candidate.valid) begin
      if (candidate.ready) result.value = candidate.value;
      else result.stall = 1'b1;
    end
    return result;
  endfunction

  assign rs1_result = resolve_source(source_regs_i.rs1_used,
      source_regs_i.rs1_addr, decoded.payload.exec_data.rs1_value,
      ex_candidate, mem_candidate, wb_candidate);
  assign rs2_result = resolve_source(source_regs_i.rs2_used,
      source_regs_i.rs2_addr, decoded.payload.exec_data.rs2_value,
      ex_candidate, mem_candidate, wb_candidate);

  always_comb begin
    result.payload = decoded.payload;
    result.payload.exec_data.rs1_value = rs1_result.value;
    result.payload.exec_data.rs2_value = rs2_result.value;
  end

  assign source_stall = !decoded.payload.exception.valid &&
      (rs1_result.stall || rs2_result.stall);
  assign result.valid = decoded.valid && !source_stall;
  assign decoded.ready = result.ready && !source_stall;

endmodule
