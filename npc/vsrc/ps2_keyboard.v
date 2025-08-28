// ps2串行转并行
module ps2_keyboard (
    input rst,
    input clk,
    input d_serial,
    output [7:0] data,
    output ready
);

  wire clk_n = ~clk;
  reg [9:0] buffer;
  reg [3:0] cnt;

  wire full = cnt == 4'd10;
  wire effective = (buffer[0] == 0) && (^buffer[9:1]) && (d_serial);
  assign ready = full & effective;
  assign data  = buffer[8:1];

  always @(posedge clk_n) begin
    if (rst | ready) begin
      buffer <= 0;
      cnt <= 0;
    end else begin
      buffer <= {d_serial, buffer[9:1]};
      cnt <= cnt + 1;
    end
  end

endmodule


//解码按键信息
module keyboard2key #(
    KEY_NUM = 5
) (
    input rst,
    input en,
    input clk,
    input [7:0] din,
    input [8*KEY_NUM-1:0] key_lut,
    output reg [KEY_NUM-1:0] key
);

  reg state;  // 上一位是否为按键结束标识位
  wire [KEY_NUM-1:0] key_now;
  wire [KEY_NUM-1:0] key_new;

  genvar i;
  generate
    for (i = 0; i < KEY_NUM; i = i + 1) begin : gen_loop
      assign key_now[i] = &(din == key_lut[8*i+7:8*i]);
    end
  endgenerate
  assign key_new = state ? key ^ key_now : key | key_now;

  always @(posedge clk) begin
    if (rst) begin
      key   <= 0;
      state <= 0;
    end else if (en) begin
      key   <= key_new;
      state <= (din == 8'hF0);
    end
  end

endmodule
