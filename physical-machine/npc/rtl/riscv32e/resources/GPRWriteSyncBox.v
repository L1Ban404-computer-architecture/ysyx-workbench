import "DPI-C" function void gprWriteSync(
    input byte rd,
    input int data
);

module GPRWriteSyncBox (
    input clock,
    input reset,
    input gprWVaild,
    input gprWReady,
    input [4:0] rd,
    input [31:0] data
);
    reg sended;
    always @(posedge clock) begin
        if (reset) begin
            sended <= 1'b0;
        end else if (gprWReady) begin
            sended <= 1'b0;
        end else if (gprWVaild) begin
            sended <= 1'b1;
        end
    end
    always @(posedge clock) begin
        if (gprWVaild && !sended) begin
            gprWriteSync({{3{1'b0}}, rd}, data);
        end
    end

endmodule
