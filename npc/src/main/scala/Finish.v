module MyBlackBox (
  input [31:0] instruction
);
  always @* begin
    if (instruction == 32'h0000006f) $finish;
  end
endmodule
