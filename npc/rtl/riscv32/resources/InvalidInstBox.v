import "DPI-C" function void invalid();
module InvalidInstBox (
  input clock,
  input reset,
  input invFlag
);
  always @(posedge clock) begin
    if (invFlag & ~reset) begin
      invalid();
    end
  end
endmodule
