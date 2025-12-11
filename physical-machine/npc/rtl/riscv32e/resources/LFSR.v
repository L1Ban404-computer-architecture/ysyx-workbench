// Linear Feedback Shift Register (LFSR) for generating pseudo-random sequences
// This LFSR uses a 32-bit polynomial: x^32 + x^31 + x^29 + x^1 + 1

module LFSR #(
    parameter SEED = 32'h1_2345_6789  // Initial seed value
) (
    input clock,
    input reset,
    output [31:0] random_out
);

  reg [31:0] lfsr_reg;

  // Compute the feedback bit using XOR of tap positions
  wire feedback = lfsr_reg[31] ^ lfsr_reg[30] ^ lfsr_reg[28] ^ lfsr_reg[0];

  always @(posedge clock) begin
    if (reset) begin
      // Initialize with configured seed
      lfsr_reg <= SEED;
    end else begin
      // Shift left and insert feedback at position 0
      lfsr_reg <= {lfsr_reg[30:0], feedback};
    end
  end

  assign random_out = lfsr_reg;

endmodule
