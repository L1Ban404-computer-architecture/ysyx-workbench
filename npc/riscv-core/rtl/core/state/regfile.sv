module regfile
  import riscv_core_pkg::*;
(

  input logic clk_i,

  gpr_read_if.responder gpr_read,
  gpr_write_if.consumer wb
);

  word_t regs_q[GprCount-1:1];
  logic wb_write;

  assign wb_write = wb.valid && (wb.payload.rd_addr != ZeroReg) && (int'(wb.payload.rd_addr) < GprCount);

  always_comb begin
    gpr_read.rs1_value = '0;
    gpr_read.rs2_value = '0;
    for (int i = 1; i < GprCount; i++) begin
      if (gpr_read.rs1_addr == reg_addr_t'(i)) gpr_read.rs1_value |= regs_q[i];
      if (gpr_read.rs2_addr == reg_addr_t'(i)) gpr_read.rs2_value |= regs_q[i];
    end
  end

  always_ff @(posedge clk_i) begin
    if (wb_write) begin
      regs_q[wb.payload.rd_addr] <= wb.payload.wdata;
    end
  end

endmodule
