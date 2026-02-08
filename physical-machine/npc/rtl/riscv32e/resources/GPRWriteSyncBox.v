import "DPI-C" function void gprWriteSync(
    input byte rd,
    input int data
);

module GPRWriteSyncBox (
    input gprWVaild,
    input [4:0] rd,
    input [31:0] data
);

    always @(*) begin
        if (gprWVaild) begin
            gprWriteSync({{3{1'b0}}, rd}, data);
        end
    end

endmodule
