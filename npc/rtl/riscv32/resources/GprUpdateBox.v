import "DPI-C" function void cpu_gpr_update(input int regs[]);

module GprUpdateBox (
  input clock,
  input [31:0] regs[31:0]
);

  always @(posedge clock) begin
    cpu_gpr_update(regs);
  end

endmodule
