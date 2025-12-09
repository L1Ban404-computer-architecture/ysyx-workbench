import "DPI-C" function int inst_read(input int raddr);

module InstReadBox (
  input reset,
  input clock,
  input pcValid,
  input [31:0] pc,
  output reg instValid,
  output reg [31:0] inst
);
  always @(posedge clock) begin
    if (reset || !pcValid) begin
      inst <= 32'b0;
      instValid <= 1'b0;
    end else begin
      inst <= inst_read(pc);
      instValid <= 1'b1;
    end
  end
endmodule
