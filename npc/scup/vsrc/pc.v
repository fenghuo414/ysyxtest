module pc(
    input clk,
    input rst,
    input branch,
    input [3:0] branch_target,
    output reg [3:0] pc
);

always @(posedge clk or posedge rst) begin
    if (rst)
        pc <= 0;
    else if (branch)
        pc <= branch_target;
    else
        pc <= pc + 1;
end
endmodule
