import "DPI-C" function int mem_read(input int raddr);
import "DPI-C" function void mem_write(
  input int  waddr,
  input int  wdata,
  input byte bytenum
);

module MemBox (
    input clock,
    input reset,

    // AR channel (Read Address)
    input  [31:0] bus_ar_bits_addr,
    input         bus_ar_valid,
    output        bus_ar_ready,

    // R channel (Read Data)
    output [31:0] bus_r_bits_data,
    output        bus_r_valid,
    input         bus_r_ready,

    // AW channel (Write Address)
    input  [31:0] bus_aw_bits_addr,
    input         bus_aw_valid,
    output        bus_aw_ready,

    // W channel (Write Data)
    input  [31:0] bus_w_bits_data,
    input  [ 3:0] bus_w_bits_strb,
    input         bus_w_valid,
    output        bus_w_ready,

    // B channel (Write Response)
    output bus_b_valid,
    input  bus_b_ready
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

  // ===== Read Path =====
  // State machine: IDLE -> AR_PENDING -> R_RESPONSE
  localparam READ_IDLE = 2'b00;
  localparam READ_PENDING = 2'b01;
  localparam READ_RESPONSE = 2'b10;

  reg  [ 1:0] read_state;
  reg  [ 2:0] read_delay_counter;
  reg  [ 2:0] read_delay_target;
  reg  [31:0] rdata_reg;

  wire [ 2:0] read_delay = random_value[2:0];
  wire        ar_handshake = bus_ar_valid && bus_ar_ready;

  assign bus_ar_ready = (read_state == READ_IDLE);
  assign bus_r_valid = (read_state == READ_RESPONSE);
  assign bus_r_bits_data = bus_r_valid ? rdata_reg : 32'b0;

  always @(posedge clock) begin
    if (reset) begin
      read_state <= READ_IDLE;
      read_delay_counter <= 3'b0;
      read_delay_target <= 3'b0;
      rdata_reg <= 32'b0;
    end else begin
      case (read_state)
        READ_IDLE: begin
          if (ar_handshake) begin
            rdata_reg <= mem_read(bus_ar_bits_addr);
            read_delay_target <= read_delay;
            read_delay_counter <= 3'b0;
            read_state <= READ_PENDING;
          end
        end
        READ_PENDING: begin
          if (read_delay_counter >= read_delay_target) begin
            read_state <= READ_RESPONSE;
          end else begin
            read_delay_counter <= read_delay_counter + 1;
          end
        end
        READ_RESPONSE: begin
          if (bus_r_ready) begin
            read_state <= READ_IDLE;
          end
        end
        default: read_state <= READ_IDLE;
      endcase
    end
  end

  // ===== Write Path =====
  // State machine for write: IDLE -> AW_PENDING -> W_PENDING -> EXEC -> B_RESPONSE
  localparam WRITE_IDLE = 3'b000;
  localparam WRITE_AW_PENDING = 3'b001;
  localparam WRITE_EXEC = 3'b011;
  localparam WRITE_RESPONSE = 3'b100;

  reg  [ 2:0] write_state;
  reg  [ 2:0] write_delay_counter;
  reg  [ 2:0] write_delay_target;
  reg  [31:0] waddr_reg;
  reg  [31:0] wdata_reg;
  reg  [ 3:0] wstrb_reg;

  wire [ 2:0] write_delay = random_value[5:3];
  wire        aw_handshake = bus_aw_valid && bus_aw_ready;
  wire        w_handshake = bus_w_valid && bus_w_ready;

  assign bus_aw_ready = (write_state == WRITE_IDLE);
  assign bus_w_ready  = (write_state == WRITE_AW_PENDING);
  assign bus_b_valid  = (write_state == WRITE_RESPONSE);
  // assign bresp   = 2'b00;  // OKAY response

  always @(posedge clock) begin
    if (reset) begin
      write_state <= WRITE_IDLE;
      write_delay_counter <= 3'b0;
      write_delay_target <= 3'b0;
      waddr_reg <= 32'b0;
      wdata_reg <= 32'b0;
      wstrb_reg <= 4'b0;
    end else begin
      case (write_state)
        WRITE_IDLE: begin
          if (aw_handshake) begin
            waddr_reg   <= bus_aw_bits_addr;
            write_state <= WRITE_AW_PENDING;
          end
        end
        WRITE_AW_PENDING: begin
          if (w_handshake) begin
            wdata_reg <= bus_w_bits_data;
            wstrb_reg <= bus_w_bits_strb;
            write_delay_target <= write_delay;
            write_delay_counter <= 3'b0;
            write_state <= WRITE_EXEC;
          end
        end
        WRITE_EXEC: begin
          if (write_delay_counter >= write_delay_target) begin
            // Execute write after delay
            mem_write(waddr_reg, wdata_reg, {4'b0, wstrb_reg});
            write_state <= WRITE_RESPONSE;
          end else begin
            write_delay_counter <= write_delay_counter + 1;
          end
        end
        WRITE_RESPONSE: begin
          if (bus_b_ready) begin
            write_state <= WRITE_IDLE;
          end
        end
        default: write_state <= WRITE_IDLE;
      endcase
    end
  end

endmodule
