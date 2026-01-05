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
    input  [31:0] araddr,
    input         arvalid,
    output        arready,

    // R channel (Read Data)
    output [31:0] rdata,
    output [ 1:0] rresp,
    output        rvalid,
    input         rready,

    // AW channel (Write Address)
    input  [31:0] awaddr,
    input         awvalid,
    output        awready,

    // W channel (Write Data)
    input  [31:0] wdata,
    input  [ 3:0] wstrb,
    input         wvalid,
    output        wready,

    // B channel (Write Response)
    output [1:0] bresp,
    output       bvalid,
    input        bready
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
  wire        ar_handshake = arvalid && arready;

  assign arready = (read_state == READ_IDLE);
  assign rvalid  = (read_state == READ_RESPONSE);
  assign rdata   = rvalid ? rdata_reg : 32'b0;
  assign rresp   = 2'b00;  // OKAY response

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
            rdata_reg <= mem_read(araddr);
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
          if (rready) begin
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
  wire        aw_handshake = awvalid && awready;
  wire        w_handshake = wvalid && wready;

  assign awready = (write_state == WRITE_IDLE);
  assign wready  = (write_state == WRITE_AW_PENDING);
  assign bvalid  = (write_state == WRITE_RESPONSE);
  assign bresp   = 2'b00;  // OKAY response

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
            waddr_reg   <= awaddr;
            write_state <= WRITE_AW_PENDING;
          end
        end
        WRITE_AW_PENDING: begin
          if (w_handshake) begin
            wdata_reg <= wdata;
            wstrb_reg <= wstrb;
            write_delay_target <= write_delay;
            write_delay_counter <= 3'b0;
            write_state <= WRITE_EXEC;
          end
        end
        WRITE_EXEC: begin
          if (write_delay_counter >= write_delay_target) begin
            // Execute write after delay
            mem_write(waddr_reg, wdata_reg, {28'b0, wstrb_reg});
            write_state <= WRITE_RESPONSE;
          end else begin
            write_delay_counter <= write_delay_counter + 1;
          end
        end
        WRITE_RESPONSE: begin
          if (bready) begin
            write_state <= WRITE_IDLE;
          end
        end
        default: write_state <= WRITE_IDLE;
      endcase
    end
  end

endmodule
