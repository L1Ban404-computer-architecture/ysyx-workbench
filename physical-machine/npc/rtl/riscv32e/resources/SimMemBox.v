import "DPI-C" function int mem_access(
    input int addr,
    input int wdata,
    input byte wmask,
    input byte wen
);

module SimMemBox (
    input clock,
    input ren,
    input wen,
    input [31:0] addr,
    input [31:0] wdata,
    input [3:0] wmask,
    output [31:0] rdata
);

    assign rdata = (ren) ? mem_access(addr, 0, 0, 0) : 32'b0;

    reg [31:0] unused;
    always @(posedge clock) begin
        if (wen) begin
            unused = mem_access(addr, wdata, {4'b0, wmask}, 1);
        end
    end

endmodule
