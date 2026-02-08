import "DPI-C" function void ifSync(
    input int inst,
    input byte resp
);

module IFSyncBox (
    input ifVaild,
    input [31:0] inst,
    input [1:0] resp
);

    always @(*) begin
        if (ifVaild) begin
            ifSync(inst, {{6{1'b0}}, resp});
        end
    end

endmodule
