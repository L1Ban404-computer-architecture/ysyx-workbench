import "DPI-C" function void instBeginSync(input int pc);

module InstBeginSyncBox (
    input pcVaild,
    input [31:0] pc
);

    always @(*) begin
        if (pcVaild) begin
            instBeginSync(pc);
        end
    end

endmodule
