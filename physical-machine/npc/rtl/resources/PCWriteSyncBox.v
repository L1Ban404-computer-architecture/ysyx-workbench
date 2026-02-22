import "DPI-C" function void pcWriteSync(input int pc);

module PCWriteSyncBox (
    input clock,
    input reset,
    input pcvaild,
    input pcWReady,
    input [31:0] pc
);
    reg sended;
    always @(posedge clock) begin
        if (reset) begin
            sended <= 1'b0;
        end else if (pcWReady) begin
            sended <= 1'b0;
        end else if (pcvaild) begin
            sended <= 1'b1;
        end
    end
    always @(posedge clock) begin
        if (pcvaild && !sended) begin
            pcWriteSync(pc);
        end
    end

endmodule
