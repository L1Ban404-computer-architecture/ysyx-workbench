module PcUpdateBox (
    input        clock,
    input [31:0] pc,
    input        inst_end
);

  import "DPI-C" function void cpu_pc_update(input int pc_value);

  // Call cpu_pc_update combinationally to ensure latest PC value is read
  always @(*) begin
    if (inst_end) begin
      cpu_pc_update(pc);
    end
  end

endmodule
