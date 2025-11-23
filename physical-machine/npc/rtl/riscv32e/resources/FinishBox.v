import "DPI-C" function void halt();
module FinishBox (
  input finish
);
  always @* begin
    if (finish) begin
      halt();
    end
  end
endmodule
