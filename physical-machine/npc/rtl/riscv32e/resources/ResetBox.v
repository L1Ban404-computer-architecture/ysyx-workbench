import "DPI-C" function void resetfun();
module ResetBox (
    input clock,
    input reset
);
  always @(*) begin
    if (reset) begin
      resetfun();
    end
  end
endmodule
