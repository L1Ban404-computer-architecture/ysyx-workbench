module PcUpdateBox (
  input clock,
  input [31:0] pc,
  input        inst_end
);

  import "DPI-C" function void cpu_pc_update(input int pc_value, input bit inst_end);

  // Call cpu_pc_update combinationally to ensure latest PC value is read
  always @(*) begin
    cpu_pc_update(pc, inst_end);
  end

endmodule
