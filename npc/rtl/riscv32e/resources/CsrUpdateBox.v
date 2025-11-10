module CsrUpdateBox (
  input [31:0] mcycle,
  input [31:0] mcycleh,
  input [31:0] mcause,
  input [31:0] mtvec,
  input [31:0] mepc,
  input [31:0] mvendorid,
  input [31:0] marchid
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
    cpu_csr_update(mcycle, mcycleh, mcause, mtvec, mepc, mvendorid, marchid);
  end

endmodule


