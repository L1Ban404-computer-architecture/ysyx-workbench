module CsrUpdateBox (
  input [31:0] regs_0,
  input [31:0] regs_1,
  input [31:0] regs_2,
  input [31:0] regs_3,
  input [31:0] regs_4,
  input [31:0] regs_5,
  input [31:0] regs_6
);

  import "DPI-C" function void cpu_csr_update(
    input int mcycle,
    input int mcycleh,
    input int mcause,
    input int mtvec,
    input int mepc,
    input int mvendorid,
    input int marchid
  );
  always @(*) begin
    cpu_csr_update(regs_0, regs_1, regs_2, regs_3, regs_4, regs_5, regs_6);
  end

endmodule


