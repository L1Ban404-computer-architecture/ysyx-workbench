// 将字节或半字复制到各通道，由总线写掩码选择真正写入的位置。
module ysyx_25080230_store_data_unit
  import riscv_core_pkg::*;
(

  input mem_size_e size_i,
  input word_t wdata_i,
  output word_t lane_data_o
);

  always_comb begin
    case (size_i)
      // 复制子字可让同一写入数据适配字内的任意合法位置。
      MEM_SIZE_BYTE: lane_data_o = {(XLen / 8) {wdata_i[7:0]}};
      MEM_SIZE_HALF: lane_data_o = {(XLen / 16) {wdata_i[15:0]}};
      default: lane_data_o = wdata_i;
    endcase
  end

endmodule
