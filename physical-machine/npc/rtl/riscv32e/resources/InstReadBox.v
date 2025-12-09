import "DPI-C" function int inst_read(input int raddr);

module InstReadBox (
  input [31:0] pc,
  input reset,
  input clock,
  output reg [31:0] inst
);
  always @(*) begin
    if (reset) begin
      inst = 32'b0;
    end else begin
      inst = inst_read(pc);
    end
  end
endmodule
