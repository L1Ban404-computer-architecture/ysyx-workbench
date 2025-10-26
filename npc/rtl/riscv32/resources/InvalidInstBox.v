import "DPI-C" function void invalid();
module InvalidInstBox (
  input invFlag
);
  always @* begin
    if (invFlag) begin
      invalid();
    end
  end
endmodule
