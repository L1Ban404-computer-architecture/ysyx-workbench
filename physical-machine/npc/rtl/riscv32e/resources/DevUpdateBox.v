import "DPI-C" function void dev_update(
  input int dev_type,
  input int dev_write,
  input int dev_addr,
  input int dev_data
);

module DevUpdateBox (
    input        clock,
    input        reset,
    input [31:0] devType,
    input [31:0] devReadWrite,
    input [31:0] devAddr,
    input [31:0] devData
);

  always @(posedge clock) begin
    if (!reset && (devReadWrite[0] || devReadWrite[1])) begin
      dev_update(devType, {31'b0, devReadWrite[0]}, devAddr, devData);
    end
  end

endmodule
