module encoder (
    input  [7:0] din,
    output [2:0] dout,
    output       hit
);

  assign hit = |din;

  assign dout = din[7] ? 3'd7 :
                din[6] ? 3'd6 :
                din[5] ? 3'd5 :
                din[4] ? 3'd4 :
                din[3] ? 3'd3 :
                din[2] ? 3'd2 :
                din[1] ? 3'd1 : 3'b0;

endmodule
