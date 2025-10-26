module PcUpdateBox (
  input clock,
  input [31:0] pc
);

  import "DPI-C" function void cpu_pc_update(input int pc_value);

  always @(posedge clock) begin
    cpu_pc_update(pc);
  end

endmodule
