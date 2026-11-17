// The golden cells define reset priority independently of the export adapter.
module export_reset_enable(input CLK, EN, SRST, input [7:0] D, output [63:0] Q);
  genvar c, e, r;
  generate
    for (c = 0; c < 2; c = c+1) begin : gen_clock
      for (e = 0; e < 2; e = e+1) begin : gen_enable
        for (r = 0; r < 2; r = r+1) begin : gen_reset
          \$sdffe #(.WIDTH(8), .CLK_POLARITY(c), .EN_POLARITY(e),
              .SRST_POLARITY(r), .SRST_VALUE(8'ha5)) reference (
            .CLK(CLK), .EN(EN), .SRST(SRST), .D(D), .Q(Q[(c*4+e*2+r)*8+:8]));
        end
      end
    end
  endgenerate
endmodule
