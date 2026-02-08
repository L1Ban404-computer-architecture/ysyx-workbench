import "DPI-C" function void pcWriteSync(input int pc);

module PCWriteSyncBox (
    input pcvaild,
    input [31:0] pc
);

    always @(*) begin
        if (pcvaild) begin
            pcWriteSync(pc);
        end
    end

endmodule
