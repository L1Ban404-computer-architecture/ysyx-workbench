import "DPI-C" function void idSync(input byte invalidInst);

module IDSyncBox (
    input idVaild,
    input invalidInst
);

    always @(*) begin
        if (idVaild) begin
            idSync({{7{1'b0}}, invalidInst});
        end
    end

endmodule
