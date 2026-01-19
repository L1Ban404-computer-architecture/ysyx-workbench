module ExcpBox (
    input         excpBux_valid,
    output        excpBux_ready,
    input  [31:0] excpBux_bits_pc,
    input  [31:0] excpBux_bits_cause,
    input  [31:0] excpBux_bits_tval
);
  import "DPI-C" function void npc_excp(
    input int pc,
    input int cause,
    input int tval
  );

  assign excpBux_ready = 1'b1;

  always @(*) begin
    if (excpBux_valid) begin
      npc_excp(excpBux_bits_pc, excpBux_bits_cause, excpBux_bits_tval);
    end
  end
endmodule
