import "DPI-C" function void reset();
module InvalidInstBox (
    input clock,
    input reset
);
  always @(posedge clock) begin
    if (reset) begin
      reset();
    end
  end
endmodule
