module FinishBox (
  input [31:0] instruction
);
  always @* begin
    if (instruction == 32'h00100073) $finish;
  end
endmodule
