module ex7_new (
  input ps2_clk,
  input ps2_data,
  input clk,
  input btn,
  output [7:0] ledr,
  output [7:0] seg0,
  output [7:0] seg1,
  output [7:0] seg2,
  output [7:0] seg3
);

  wire ready;
  reg nextdata_n;
  wire overflow;
  wire [7:0] data;
  ps2_keyboard i0 (
    .clk(clk),
    .clrn(!btn),
    .ps2_clk(ps2_clk),
    .ps2_data(ps2_data),
    .data(data),
    .ready(ready),
    .nextdata_n(nextdata_n),
    .overflow(overflow)
  );

  // 按键查找表，从左到右以此为1,2,3,a,b,c,shift,ctrl
  wire [8*8-1:0] key_lut = {8'h16, 8'h1E, 8'h26, 8'h1C, 8'h32, 8'h21, 8'h12, 8'h14};
  reg decode_en;
  wire [7:0] count;
  wire [7:0] key_code;
  keyboard_decode i1 (
    .rst     (btn),
    .en      (decode_en),
    .clk     (clk),
    .din     (data),
    .key_lut (key_lut),
    .key     (ledr),
    .key_code(key_code),
    .count   (count)
  );

  // 处理控制信号，当 ready=1 时，拉低一个周期表示取走数据并解码
  always @(posedge clk or posedge btn) begin
    if (btn) begin
      nextdata_n <= 1'b1;
      decode_en  <= 1'b0;
    end else if (ready) begin
      nextdata_n <= 1'b0;  // 下个时钟周期取走数据
      decode_en  <= 1'b1;  // 下个时钟周期使能解码器
    end else begin
      nextdata_n <= 1'b1;
      decode_en  <= 1'b0;
    end
  end
  // 检测当前是否有按键按下
  wire high_detected;
  ps2_high_detect i2 (
    .ps2_clk (ps2_clk),
    .ps2_data(ps2_data),
    .high_out(high_detected)
  );

  // 显示按键计数
  seg_en s0 (
    .data(count[3:0]),
    .dot (1'b1),
    .en_n(high_detected),
    .led (seg0)
  );
  seg_en s1 (
    .data(count[7:4]),
    .dot (1'b1),
    .en_n(high_detected),
    .led (seg1)
  );

  // 显示当前按键的ASCII码
  wire [8*9-1:0] ascii_lut = {8'h31, 8'h32, 8'h33, 8'h61, 8'h62, 8'h63, 8'h41, 8'h42, 8'h43};
  wire [7:0] ascii_code;
  key2ascii i3 (
    .key_code(key_code),
    .shift(ledr[1]),
    .ascii_lut(ascii_lut),
    .ascii_code(ascii_code)
  );
  seg_en s2 (
    .data(ascii_code[3:0]),
    .dot (1'b1),
    .en_n(high_detected || ledr[0] || ledr[1]),
    .led (seg2)
  );
  seg_en s3 (
    .data(ascii_code[7:4]),
    .dot (1'b1),
    .en_n(high_detected || ledr[0] || ledr[1]),
    .led (seg3)
  );
endmodule

module ps2_keyboard (
  clk,
  clrn,
  ps2_clk,
  ps2_data,
  data,
  ready,
  nextdata_n,
  overflow
);
  input clk, clrn, ps2_clk, ps2_data;
  input nextdata_n;
  output [7:0] data;
  output reg ready;
  output reg overflow;  // fifo overflow
  // internal signal, for test
  reg [9:0] buffer;  // ps2_data bits
  reg [7:0] fifo                     [7:0];  // data fifo
  reg [2:0] w_ptr, r_ptr;  // fifo write and read pointers
  reg [3:0] count;  // count ps2_data bits
  // detect falling edge of ps2_clk
  reg [2:0] ps2_clk_sync;

  always @(posedge clk) begin
    ps2_clk_sync <= {ps2_clk_sync[1:0], ps2_clk};
  end

  wire sampling = ps2_clk_sync[2] & ~ps2_clk_sync[1];

  always @(posedge clk) begin
    if (clrn == 0) begin  // reset
      count <= 0;
      w_ptr <= 0;
      r_ptr <= 0;
      overflow <= 0;
      ready <= 0;
    end else begin
      if (ready) begin  // read to output next data
        if (nextdata_n == 1'b0)  //read next data
          begin
          r_ptr <= r_ptr + 3'b1;
          if (w_ptr == (r_ptr + 1'b1))  //empty
            ready <= 1'b0;
        end
      end
      if (sampling) begin
        if (count == 4'd10) begin
          if ((buffer[0] == 0) &&  // start bit
            (ps2_data) &&  // stop bit
            (^buffer[9:1])) begin  // odd  parity
            fifo[w_ptr] <= buffer[8:1];  // kbd scan code
            w_ptr <= w_ptr + 3'b1;
            ready <= 1'b1;
            overflow <= overflow | (r_ptr == (w_ptr + 3'b1));
          end
          count <= 0;  // for next
        end else begin
          buffer[count] <= ps2_data;  // store ps2_data
          count <= count + 3'b1;
        end
      end
    end
  end
  assign data = fifo[r_ptr];  //always set output data

endmodule

module keyboard_decode #(
  KEY_NUM = 8
) (
  input clk,
  input rst,
  input en,

  input [7:0] din,
  input [8*KEY_NUM-1:0] key_lut,
  output reg [KEY_NUM-1:0] key,
  output reg [KEY_NUM-1:0] key_code,
  output reg [7:0] count
);

  reg state;  // 上一位是否为按键结束标识位
  wire [KEY_NUM-1:0] key_code_new;  // 当前输入匹配结果
  wire [KEY_NUM-1:0] key_new;  // 新的按键状态
  wire key_add;  // 是否按下新的按键

  genvar i;
  generate
    for (i = 0; i < KEY_NUM; i = i + 1) begin : gen_loop
      assign key_code_new[i] = &(din == key_lut[8*i+7:8*i]);
    end
  endgenerate
  assign key_new = state ? key ^ key_code_new : key | key_code_new;
  assign key_add = |(key_new & ~key);
  always @(posedge clk) begin
    if (rst) begin
      key <= 0;
      state <= 0;
      count <= 0;
      key_code <= 0;
    end else if (en) begin
      key <= key_new;
      state <= (din == 8'hF0);
      count <= {7'b0, key_add} + count;
      key_code <= key_code_new;
    end else begin
      key <= key;
      state <= state;
      count <= count;
      key_code <= key_code;
    end
  end

endmodule

module ps2_high_detect (
  input  wire ps2_clk,
  input  wire ps2_data,
  output reg  high_out
);

  reg [3:0] cnt;  // 计数器，能数到10

  always @(posedge ps2_clk) begin
    if (ps2_data) begin
      if (cnt < 4'd10) cnt <= cnt + 1;
      else cnt <= cnt;
    end else begin
      cnt <= 0;
    end
  end

  always @(*) begin
    high_out = (cnt == 4'd10);
  end

endmodule

module key2ascii (
  input wire [7:0] key_code,
  input wire shift,
  input wire [8*9-1:0] ascii_lut,
  output reg [7:0] ascii_code
);
  always @(*) begin
    case (key_code)
      8'b10000000: ascii_code = ascii_lut[8*9-1:8*8];
      8'b01000000: ascii_code = ascii_lut[8*8-1:8*7];
      8'b00100000: ascii_code = ascii_lut[8*7-1:8*6];
      8'b00010000: ascii_code = shift ? ascii_lut[8*3-1:8*2] : ascii_lut[8*6-1:8*5];
      8'b00001000: ascii_code = shift ? ascii_lut[8*2-1:8*1] : ascii_lut[8*5-1:8*4];
      8'b00000100: ascii_code = shift ? ascii_lut[8*1-1:8*0] : ascii_lut[8*4-1:8*3];
      default: ascii_code = 8'h00;
    endcase
  end
endmodule
