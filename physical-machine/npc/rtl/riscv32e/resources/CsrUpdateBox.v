module CsrUpdateBox #(
  parameter NUM_REGS = 8
) (
  input [(NUM_REGS*32-1):0] regs
);

  import "DPI-C" function void cpu_csr_update(input int regs_array[]);
  int regs_array[NUM_REGS];
  integer i;

  always @(*) begin
    for (i = 0; i < NUM_REGS; i = i + 1) begin
      regs_array[i] = regs[i*32+:32];
    end
    cpu_csr_update(regs_array);
  end

endmodule


