module GprUpdateBox (
  input [(32*32-1):0] regs
);

  import "DPI-C" function void cpu_gpr_update(input reg [31:0] regs_array[]);

  reg [31:0] regs_array[0:31];
  integer i;

  always @(*) begin
    for (i = 0; i < 32; i = i + 1) begin
      regs_array[i] = regs[i*32+:32];
    end
    cpu_gpr_update(regs_array);
  end

endmodule


