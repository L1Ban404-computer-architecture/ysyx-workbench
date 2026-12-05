module load_data_unit
  import riscv_core_pkg::*;
(

  input mem_size_e size_i,
  input logic sign_ext_i,
  input logic [1:0] addr_offset_i,
  input word_t rdata_i,
  output word_t load_data_o
);

  logic [4:0] shift_amount;
  word_t shifted_data;

  assign shift_amount = {addr_offset_i, 3'b000};
  assign shifted_data = rdata_i >> shift_amount;

  always_comb begin
    case (size_i)
      MEM_SIZE_BYTE: load_data_o =
          {{(XLen - 8) {sign_ext_i && shifted_data[7]}}, shifted_data[7:0]};
      MEM_SIZE_HALF: load_data_o =
          {{(XLen - 16) {sign_ext_i && shifted_data[15]}}, shifted_data[15:0]};
      MEM_SIZE_WORD: load_data_o = shifted_data;
      default: load_data_o = '0;
    endcase
  end

endmodule
