import "DPI-C" function void halt(input int ret);
module FinishBox (
  input finish,
  input [31:0] ret
);
  always @* begin
    if (finish) begin
      halt(ret);
    end
  end
endmodule
