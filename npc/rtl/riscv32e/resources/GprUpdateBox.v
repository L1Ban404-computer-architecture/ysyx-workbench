module GprUpdateBox (
  input [(32*32-1):0] regs
);

  import "DPI-C" function void cpu_gpr_update(input int regs_array[]);

  int regs_array[32];
  integer i;

  always @(*) begin
    for (i = 0; i < 32; i = i + 1) begin
      regs_array[i] = regs[i*32+:32];
    end
    cpu_gpr_update(regs_array);
  end


  // int arr[4];
  // int dynArr[];
  // initial begin
  //   arr = '{4, 5, 6, 7};
  //   cpu_gpr_update(arr);
  //   dynArr = new[6];
  //   dynArr = '{8, 9, 10, 11, 12, 13};
  //   cpu_gpr_update(dynArr);
  // end

endmodule


