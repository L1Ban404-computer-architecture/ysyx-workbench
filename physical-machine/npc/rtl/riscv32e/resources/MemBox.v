import "DPI-C" function int mem_read(input int raddr);
import "DPI-C" function void mem_write(
  input int  waddr,
  input int  wdata,
  input byte bytenum
);

module MemBox (
    input         clock,
    input         reset,
    input         reqValid,
    input  [31:0] addr,
    input         wen,
    input         ren,
    input  [ 7:0] bytenum,   // 1, 2, or 4 bytes
    input  [31:0] wdata,
    output [31:0] rdata,
    output        respValid
);

  // LFSR instance for random delay generation
  wire [31:0] random_value;
  LFSR #(
      .SEED(32'h_ABCD_EF00)
  ) lfsr_inst (
      .clock(clock),
      .reset(reset),
      .random_out(random_value)
  );

  // State machine: IDLE -> PROCESSING -> complete
  localparam IDLE = 2'b00;
  localparam PROCESSING = 2'b01;
  localparam COMPLETE = 2'b10;

  reg [1:0] state;
  reg [4:0] delay_counter;
  reg [4:0] delay_target;
  reg [31:0] rdata_reg;

  // Generate random delay (1-10 cycles) using lower bits of LFSR
  wire [3:0] random_delay = random_value[3:0];
  wire [3:0] actual_delay = (random_delay < 4'd1) ? 4'd1 : 
                            (random_delay > 4'd10) ? 4'd10 : random_delay;

  // Response valid when in COMPLETE state
  assign respValid = (state == COMPLETE);
  assign rdata = respValid ? rdata_reg : 32'b0;

  always @(posedge clock) begin
    if (reset) begin
      state <= IDLE;
      delay_counter <= 4'b0;
      delay_target <= 4'b0;
      rdata_reg <= 32'b0;
    end else begin
      case (state)
        IDLE: begin
          if (reqValid && (wen || ren)) begin
            if (wen) begin
              mem_write(addr, wdata, bytenum);
            end else if (ren) begin
              rdata_reg <= mem_read(addr);
            end
            // Set random delay
            delay_target <= actual_delay;
            delay_counter <= 4'b0;
            state <= PROCESSING;
          end
        end
        PROCESSING: begin
          if (delay_counter >= delay_target) begin
            state <= COMPLETE;
          end else begin
            delay_counter <= delay_counter + 1;
          end
        end
        COMPLETE: begin
          state <= IDLE;
        end
        default: state <= IDLE;
      endcase
    end
  end

endmodule
