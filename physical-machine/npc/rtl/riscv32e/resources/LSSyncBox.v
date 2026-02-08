import "DPI-C" function void lsSync(
    input int memRdata,
    input int memWdata,
    input byte memWstrb,
    input byte resp
);

module LSSyncBox (
    input lsVaild,
    input [31:0] memRdata,
    input [31:0] memWdata,
    input [3:0] memWstrb,
    input [1:0] resp
);

    always @(*) begin
        if (lsVaild) begin
            lsSync(memRdata, memWdata, {{4{1'b0}}, memWstrb}, {{6{1'b0}}, resp});
        end
    end

endmodule
