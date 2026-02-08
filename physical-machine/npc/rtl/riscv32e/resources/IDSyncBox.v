import "DPI-C" function void idSync(input byte invalidInst);

module IDSyncBox (
    input clock,
    input reset,
    input idVaild,
    input idReady,
    input invalidInst
);
    reg sended;
    always @(posedge clock) begin
        if (reset) begin
            sended <= 1'b0;
        end else if (idReady) begin
            sended <= 1'b0;
        end else if (idVaild) begin
            sended <= 1'b1;
        end
    end
    always @(posedge clock) begin
        if (idVaild && !sended) begin
            idSync({{7{1'b0}}, invalidInst});
        end
    end

endmodule
