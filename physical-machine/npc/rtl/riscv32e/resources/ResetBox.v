import "DPI-C" function void resetfun();
module ResetBox (
    input clock,
    input reset
);
  always @(posedge clock) begin
    if (reset) begin
      resetfun();
    end
  end
endmodule
