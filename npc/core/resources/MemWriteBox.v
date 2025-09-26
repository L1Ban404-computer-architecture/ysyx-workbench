import "DPI-C" function void mem_write(
  input int  waddr,
  input int  wdata,
  input byte wmask
);
module MemWriteBox (
  input         Clock,
  input         mem_wen,
  input  [ 1:0] byte_sel,
  input  [31:0] data_addr,
  output [31:0] data_wdata
);
  // write data
  wire [31:0] wdata;
  assign wdata = data_wdata << (data_addr[1:0] * 8);
  wire [7:0] wmask;
  assign wmask = ((byte_sel == 2'b00) ? 8'b0001 : (byte_sel == 2'b01) ? 8'b0011 : 8'b1111) <<
    data_addr[1:0];
  always @(posedge Clock) begin
    if (mem_wen) begin
      mem_write(data_addr, wdata, wmask);
    end
  end
endmodule
