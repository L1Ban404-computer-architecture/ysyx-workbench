module LSUpdateBox (
    input readEn,
    input writeEn,
    input [31:0] addr,
    input [1:0] byteCon,
    input sign,
    input [31:0] rdata,
    input [31:0] wdata
);
  import "DPI-C" function void ls_update(
    input byte readEn,
    input byte writeEn,
    input int  addr,
    input byte byteCon,
    input byte sign,
    input int  rdata,
    input int  wdata
  );

  always @(*) begin
    if (readEn) begin
      ls_update(1, 0, addr, {{6{1'b0}}, byteCon}, {{7{1'b0}}, sign}, rdata, 0);
    end else if (writeEn) begin
      ls_update(0, 1, addr, {{6{1'b0}}, byteCon}, 0, 0, wdata);
    end
  end

endmodule
