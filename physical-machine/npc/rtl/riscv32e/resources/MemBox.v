import "DPI-C" function int mem_read(input int raddr);
import "DPI-C" function void mem_write(
  input int  waddr,
  input int  wdata,
  input byte bytenum
);

module MemBox (
    input clock,
    input reset,

    input         reqValid,
    output        reqReady,
    input  [31:0] reqAddr,
    input         reqWen,
    input         reqRen,
    input  [ 7:0] reqBytenum,  // 1, 2, or 4 bytes
    input  [31:0] reqWdata,

    output [31:0] respRdata,
    output        respValid,
    input         respReady
);

  // LFSR instance for random delay generation
  wire [31:0] random_value;
  LFSR #(
      .SEED(32'h12345678)
  ) lfsr_inst (
      .clock(clock),
      .reset(reset),
      .random_out(random_value)
  );

  // State machine: IDLE -> PROCESSING -> complete
  localparam IDLE = 2'b00;
  localparam PROCESSING = 2'b01;
  localparam COMPLETE = 2'b10;

  reg  [ 1:0] state;
  reg  [ 2:0] delay_counter;
  reg  [ 2:0] delay_target;
  reg  [31:0] respRdata_reg;

  // Generate random delay (0-7 cycles) using lower bits of LFSR
  wire [ 2:0] delay = random_value[2:0];

  // Ready when IDLE; response valid when in COMPLETE state
  assign reqReady  = (state == IDLE);
  assign respValid = (state == COMPLETE);
  assign respRdata = respValid ? respRdata_reg : 32'b0;

  always @(posedge clock) begin
    if (reset) begin
      state <= IDLE;
      delay_counter <= 3'b0;
      delay_target <= 3'b0;
      respRdata_reg <= 32'b0;
    end else begin
      case (state)
        IDLE: begin
          if (reqValid && reqWen) begin
            mem_write(reqAddr, reqWdata, reqBytenum);
            delay_target <= delay;
            delay_counter <= 3'b0;
            state <= PROCESSING;
          end
          if (reqValid && reqRen) begin
            respRdata_reg <= mem_read(reqAddr);
            delay_target <= delay;
            delay_counter <= 3'b0;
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
          state <= respReady ? IDLE : COMPLETE;
        end
        default: state <= IDLE;
      endcase
    end
  end

endmodule
