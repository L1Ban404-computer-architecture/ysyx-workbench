import "DPI-C" function void exSync(
    input byte memRen,
    input byte rsize,
    input byte memWen,
    input int memAddr
);

module EXSyncBox (
    input exVaild,
    input memRen,
    input [1:0] rsize,
    input memWen,
    input [31:0] memAddr
);

    always @(*) begin
        if (exVaild) begin
            exSync({{7{1'b0}}, memRen}, {{6{1'b0}}, rsize}, {{7{1'b0}}, memWen}, memAddr);
        end
    end

endmodule
