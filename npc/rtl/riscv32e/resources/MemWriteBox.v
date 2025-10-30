import "DPI-C" function void mem_write(
  input int  waddr,
  input int  wdata,
  input byte bytenum
);

module MemWriteBox (
  input        clk,
  input        wen,
  input [ 1:0] byteCon,
  input [31:0] addr,
  input [31:0] wdata
);
  wire [7:0] bytenum = (byteCon == 2'b10) ? 4 : (byteCon == 2'b01) ? 2 : 1;
  always @(posedge clk) begin
    if (wen) mem_write(addr, wdata, bytenum);
  end
endmodule
