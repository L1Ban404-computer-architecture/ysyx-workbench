import "DPI-C" function void lsSync(
    input int memRdata,
    input int memWdata,
    input byte memWstrb,
    input byte resp
);

module LSSyncBox (
    input clock,
    input reset,
    input lsVaild,
    input lsReady,
    input [31:0] memRdata,
    input [31:0] memWdata,
    input [3:0] memWstrb,
    input [1:0] resp
);
    reg sended;
    always @(posedge clock) begin
        if (reset) begin
            sended <= 1'b0;
        end else if (lsReady) begin
            sended <= 1'b0;
        end else if (lsVaild) begin
            sended <= 1'b1;
        end
    end
    always @(posedge clock) begin
        if (lsVaild && !sended) begin
            lsSync(memRdata, memWdata, {{4{1'b0}}, memWstrb}, {{6{1'b0}}, resp});
        end
    end

endmodule
