import "DPI-C" function void ifSync(
    input int inst,
    input byte resp
);

module IFSyncBox (
    input clock,
    input reset,
    input ifVaild,
    input ifReady,
    input [31:0] inst,
    input [1:0] resp
);
    reg sended;
    always @(posedge clock) begin
        if (reset) begin
            sended <= 1'b0;
        end else if (ifReady) begin
            sended <= 1'b0;
        end else if (ifVaild) begin
            sended <= 1'b1;
        end
    end
    always @(posedge clock) begin
        if (ifVaild && !sended) begin
            ifSync(inst, {{6{1'b0}}, resp});
        end
    end

endmodule
