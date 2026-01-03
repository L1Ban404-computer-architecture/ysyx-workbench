import "DPI-C" function int inst_read(input int raddr);

// 在第一个请求结束之后才允许下一个请求进来
// 现代存储器通常支持多请求流水线，这里简化处理

module InstMemBox (
    input         clock,
    input         reset,
    input  [31:0] araddr,
    input         arvalid,
    output        arready,
    input         rready,
    output        rvalid,
    output [31:0] rdata
);

  // 状态定义
  localparam IDLE = 2'b00;
  localparam PROCESSING = 2'b01;
  localparam WAIT = 2'b10;

  // 状态寄存器
  reg  [ 1:0] state_r;

  // 数据缓冲区和延迟计数器
  reg  [31:0] data_buffer_r;
  reg  [ 2:0] delay_counter_r;

  // 随机延迟相关
  wire [31:0] random_value;

  // 实例化LFSR生成伪随机数
  LFSR #(
      .SEED(32'hDEADBEEF)
  ) lfsr_inst (
      .clock(clock),
      .reset(reset),
      .random_out(random_value)
  );

  // 组合逻辑：根据状态确定输出
  assign arready = (state_r == IDLE);
  assign rvalid  = (state_r == WAIT);
  assign rdata   = data_buffer_r;

  // 状态机处理读操作和随机延迟
  always @(posedge clock) begin
    if (reset) begin
      state_r         <= IDLE;
      data_buffer_r   <= 32'b0;
      delay_counter_r <= 3'b0;
    end else begin
      case (state_r)
        IDLE: begin
          // 当接收到有效读地址时，进入PROCESSING状态
          if (arvalid) begin
            data_buffer_r   <= inst_read(araddr);
            delay_counter_r <= random_value[2:0];
            state_r         <= PROCESSING;
          end
        end

        PROCESSING: begin
          // 延迟计数
          if (delay_counter_r > 3'b0) begin
            delay_counter_r <= delay_counter_r - 1'b1;
          end else begin
            state_r <= WAIT;
          end
        end

        WAIT: begin
          // 当数据被读取时，返回IDLE状态
          if (rready) begin
            state_r <= IDLE;
          end
        end

        default: state_r <= IDLE;
      endcase
    end
  end

endmodule

