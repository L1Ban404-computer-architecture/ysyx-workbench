import "DPI-C" function void invalid_inst();
module InvalidInstBox (
  input invalid
);
  always @* begin
    if (invalid) begin
      invalid_inst();
    end
  end
endmodule
