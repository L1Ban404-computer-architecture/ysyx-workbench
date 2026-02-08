import "DPI-C" function void instBeginSync(input int pc);

module InstBeginSyncBox (
    input clock,
    input reset,
    input pcVaild,
    input pcReady,
    input [31:0] pc
);
    reg sended;
    always @(posedge clock) begin
        if (reset) begin
            sended <= 1'b0;
        end else if (pcReady) begin
            sended <= 1'b0;
        end else if (pcVaild) begin
            sended <= 1'b1;
        end
    end
    always @(posedge clock) begin
        if (pcVaild && !sended) begin
            instBeginSync(pc);
        end
    end

endmodule
