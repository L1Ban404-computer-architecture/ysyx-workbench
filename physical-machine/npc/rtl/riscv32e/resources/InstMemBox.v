import "DPI-C" function int inst_read(input int raddr);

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

  // AXI4-Lite 读地址通道状态
  reg addr_ready_r;

  // AXI4-Lite 读数据通道状态
  reg data_valid_r;
  reg [31:0] data_buffer_r;

  // 随机延迟相关
  wire [31:0] random_value;
  reg [2:0] delay_counter_r;  // 延迟计数器（使用随机值的低3位，0-7个时钟周期）
  reg delay_active_r;  // 延迟激活标志

  // 地址通道握手信号
  wire addr_handshake = arvalid & arready;

  // 数据通道握手信号
  wire data_handshake = rvalid & rready;

  // 实例化LFSR生成伪随机数
  LFSR #(
      .SEED(32'hDEADBEEF)
  ) lfsr_inst (
      .clock(clock),
      .reset(reset),
      .random_out(random_value)
  );

  // 地址通道：当不在延迟期间时，准备接收新地址
  assign arready = addr_ready_r & ~delay_active_r;

  // 数据通道：延迟完成且数据有效时返回数据
  assign rvalid  = data_valid_r & ~delay_active_r;
  assign rdata   = data_buffer_r;

  // 状态机处理读操作和随机延迟
  always @(posedge clock) begin
    if (reset) begin
      addr_ready_r    <= 1'b1;
      data_valid_r    <= 1'b0;
      data_buffer_r   <= 32'b0;
      delay_counter_r <= 3'b0;
      delay_active_r  <= 1'b0;
    end else begin
      // 当接收到有效读地址时
      if (addr_handshake) begin
        addr_ready_r    <= 1'b0;
        // 调用DPI-C函数读取指令
        data_buffer_r   <= inst_read(araddr);
        data_valid_r    <= 1'b0;
        // 使用LFSR的低3位作为延迟周期（0-7个时钟周期）
        delay_counter_r <= random_value[2:0];
        delay_active_r  <= 1'b1;
      end  // 延迟计数
      else if (delay_active_r) begin
        if (delay_counter_r > 3'b0) begin
          delay_counter_r <= delay_counter_r - 1'b1;
        end else begin
          delay_active_r <= 1'b0;
        end
      end
      // 当数据被读取时
      if (data_handshake) begin
        addr_ready_r <= 1'b1;
        data_valid_r <= 1'b0;
      end
    end
  end

endmodule

