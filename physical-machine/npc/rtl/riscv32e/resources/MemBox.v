import "DPI-C" function int mem_read(input int raddr);
import "DPI-C" function void mem_write(
  input int  waddr,
  input int  wdata,
  input byte bytenum
);

module MemBox (
  input         clock,
  input         reset,
  input  [31:0] addr,
  input         wen,
  input         ren,
  input  [ 7:0] bytenum,  // 1, 2, or 4 bytes
  input  [31:0] wdata,
  output [31:0] rdata,
  output        reqValid
);

  // State machine: IDLE -> WAIT -> complete
  localparam IDLE = 1'b0;
  localparam WAIT = 1'b1;

  reg state;
  reg [31:0] rdata_reg;

  // Raw read data from memory
  wire [31:0] raw_rdata = mem_read(addr);

  // Request valid when in WAIT state (operation completed)
  assign reqValid = (state == WAIT);
  assign rdata = rdata_reg;

  always @(posedge clock) begin
    if (reset) begin
      state     <= IDLE;
      rdata_reg <= 32'b0;
    end else begin
      case (state)
        IDLE: begin
          if (wen) begin
            mem_write(addr, wdata, bytenum);
            state <= WAIT;
          end else if (ren) begin
            rdata_reg <= raw_rdata;
            state <= WAIT;
          end
        end
        WAIT: begin
          state <= IDLE;
        end
      endcase
    end
  end

endmodule
