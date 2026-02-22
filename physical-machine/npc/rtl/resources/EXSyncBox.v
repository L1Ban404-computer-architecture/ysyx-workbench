import "DPI-C" function void exSync(
    input byte memRen,
    input byte rsize,
    input byte memWen,
    input int memAddr
);

module EXSyncBox (
    input clock,
    input reset,
    input exVaild,
    input exReady,
    input memRen,
    input [1:0] rsize,
    input memWen,
    input [31:0] memAddr
);
    reg sended;
    always @(posedge clock) begin
        if (reset) begin
            sended <= 1'b0;
        end else if (exReady) begin
            sended <= 1'b0;
        end else if (exVaild) begin
            sended <= 1'b1;
        end
    end
    always @(posedge clock) begin
        if (exVaild && !sended) begin
            exSync({{7{1'b0}}, memRen}, {{6{1'b0}}, rsize}, {{7{1'b0}}, memWen}, memAddr);
        end
    end

endmodule
