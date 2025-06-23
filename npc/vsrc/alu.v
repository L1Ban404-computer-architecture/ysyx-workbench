module add_sub #(
    N = 4
) (
    input cin,
    input [N-1:0] a,
    input [N-1:0] b,
    output zero,
    output overflow,
    output carry,
    output [N-1:0] result
);
  wire [3:0] t;
  assign t = {N{cin}} ^ b;
  assign {carry, result} = a + t + {{N - 1{1'b0}}, cin};
  assign overflow = (a[N-1] == t[N-1]) && (result[N-1] != a[N-1]);
  assign zero = ~(|result);
endmodule

module alu #(
    N = 4
) (
    input [2:0] state,
    input [N-1:0] a,
    input [N-1:0] b,
    output reg [N-1:0] result
);
  wire cin;
  wire zero;
  wire overflow;
  wire carry;
  wire [N-1:0] add_result;
  wire compare_result;

  assign cin = state[0] | state[2];
  add_sub i0 (
      cin,
      a,
      b,
      zero,
      overflow,
      carry,
      add_result
  );
  assign compare_result = add_result[N-1] ^ overflow;

  always @(*) begin
    case (state)
      3'b010:  result = ~a;
      3'b011:  result = a & b;
      3'b100:  result = a | b;
      3'b101:  result = a ^ b;
      3'b110:  result = {{N - 1{1'b0}}, compare_result};
      3'b111:  result = {{N - 1{1'b0}}, zero};
      default: result = add_result;
    endcase
  end
endmodule
