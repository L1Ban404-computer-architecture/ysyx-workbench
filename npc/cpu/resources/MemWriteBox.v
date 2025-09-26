import "DPI-C" function void mem_write(
  input int  waddr,
  input int  wdata,
  input byte wmask
);

module MemWriteBox (
  input        clk,
  input        wen,
  input [ 1:0] byte_sel,
  input [31:0] addr,
  input [31:0] wdata
);
  wire [7:0]
    wmask = ((byte_sel == 2'b10) ? 8'b1111 : (byte_sel == 2'b01) ? 8'b0011 : 8'b0001) << addr[1:0];
  always @(posedge clk) begin
    if (wen) mem_write(addr, wdata << (addr[1:0] * 8), wmask);
  end
endmodule
