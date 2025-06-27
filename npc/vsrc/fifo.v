module async_fifo #(
    parameter DATA_WIDTH = 8,
    parameter ADDR_WIDTH = 4   // FIFO 深度为 2^ADDR_WIDTH
) (
    input                  rst,
    input                  wr_clk,
    input                  wr_en,
    input [DATA_WIDTH-1:0] din,
    input                  rd_clk,
    input                  rd_en,

    output reg [DATA_WIDTH-1:0] dout,
    output                      empty,
    output                      full
);

  /* GRAY编解码 */
  function [ADDR_WIDTH:0] bin2gray(input [ADDR_WIDTH:0] bin);
    bin2gray = (bin >> 1) ^ bin;
  endfunction
  function [ADDR_WIDTH:0] gray2bin(input [ADDR_WIDTH:0] gray);
    integer i;
    begin
      gray2bin[ADDR_WIDTH] = gray[ADDR_WIDTH];
      for (i = ADDR_WIDTH - 1; i >= 0; i = i - 1) gray2bin[i] = gray2bin[i+1] ^ gray[i];
    end
  endfunction

  // 缓冲区
  reg [DATA_WIDTH-1:0] mem[(1<<ADDR_WIDTH)-1:0];

  /* 写逻辑 */
  reg [ADDR_WIDTH:0] w_ptr;
  wire [ADDR_WIDTH:0] w_ptr_next = w_ptr + 1'b1;
  always @(posedge wr_clk) begin
    if (rst) w_ptr <= 0;
    else if (wr_en & ~full) begin
      mem[w_ptr[ADDR_WIDTH-1:0]] <= din;
      w_ptr <= w_ptr_next;
    end
  end

  /* 读逻辑 */
  reg  [ADDR_WIDTH:0] r_ptr;
  wire [ADDR_WIDTH:0] r_ptr_next = r_ptr + 1'b1;
  always @(posedge rd_clk) begin
    if (rst) begin
      r_ptr <= 0;
      dout  <= 0;
    end else if (rd_en & ~empty) begin
      dout  <= mem[r_ptr[ADDR_WIDTH-1:0]];
      r_ptr <= r_ptr_next;
    end
  end

  /*
  empty判断逻辑
  允许写指针延迟，不允许读指针延迟，因此需要在读时钟下判断
  */
  wire [ADDR_WIDTH:0] w_ptr_gray = bin2gray(w_ptr);
  reg [ADDR_WIDTH:0] w_ptr_gray_sync1, w_ptr_gray_sync2;
  always @(posedge rd_clk) begin
    w_ptr_gray_sync1 <= w_ptr_gray;
    w_ptr_gray_sync2 <= w_ptr_gray_sync1;
  end
  wire [ADDR_WIDTH:0] w_ptr_sync = gray2bin(w_ptr_gray_sync2);
  assign empty = (r_ptr == w_ptr_sync);

  /*
  full判断逻辑
  允许读指针延迟，不允许写指针延迟，因此需要在写时钟下判断
  */
  wire [ADDR_WIDTH:0] r_ptr_gray = bin2gray(r_ptr);
  reg [ADDR_WIDTH:0] r_ptr_gray_sync1, r_ptr_gray_sync2;
  always @(posedge wr_clk) begin
    r_ptr_gray_sync1 <= r_ptr_gray;
    r_ptr_gray_sync2 <= r_ptr_gray_sync1;
  end
  wire [ADDR_WIDTH:0] r_ptr_sync = gray2bin(r_ptr_gray_sync2);
  assign full = (w_ptr_next[ADDR_WIDTH] != r_ptr_sync[ADDR_WIDTH]) && 
                (w_ptr_next[ADDR_WIDTH-1:0] == r_ptr_sync[ADDR_WIDTH-1:0]);

endmodule

