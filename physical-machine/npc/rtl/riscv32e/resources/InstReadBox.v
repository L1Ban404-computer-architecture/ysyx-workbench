import "DPI-C" function int inst_read(input int raddr);

module InstReadBox (
    input reset,
    input clock,
    input pcValid,
    input [31:0] pc,
    output reg instValid,
    output reg [31:0] inst
);

  // LFSR instance for random delay generation
  wire [31:0] random_value;
  LFSR #(
      .SEED(32'h64164813)
  ) lfsr_inst (
      .clock(clock),
      .reset(reset),
      .random_out(random_value)
  );

  // State machine: IDLE -> PROCESSING -> COMPLETE
  localparam IDLE = 2'b00;
  localparam PROCESSING = 2'b01;
  localparam COMPLETE = 2'b10;

  reg [1:0] state;
  reg [7:0] delay_counter;
  reg [7:0] delay_target;
  reg [31:0] inst_reg;

  // Generate random delay (1-5 cycles) using lower bits of LFSR
  wire [7:0] random_delay = {4'b0000, random_value[3:0]};
  wire [7:0] actual_delay = (random_delay < 8'd1) ? 8'd1 : 
                            (random_delay > 8'd5) ? 8'd5 : random_delay;

  // Instruction valid when in COMPLETE state
  assign instValid = (state == COMPLETE);
  assign inst = instValid ? inst_reg : 32'b0;

  always @(posedge clock) begin
    if (reset) begin
      state <= IDLE;
      delay_counter <= 8'b0;
      delay_target <= 8'b0;
      inst_reg <= 32'b0;
    end else begin
      case (state)
        IDLE: begin
          if (pcValid) begin
            inst_reg <= inst_read(pc);
            // Set random delay
            delay_target <= actual_delay;
            delay_counter <= 8'b0;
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
