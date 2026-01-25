module alu(
    input         is_add,
    input         is_li,
    input         is_bne,
    input  [1:0]  rd,
    input  [1:0]  rs1,
    input  [1:0]  rs2,
    input  [3:0]  imm,
    input  [3:0]  addr1,
    input  [7:0]  rdata1,
    input  [7:0]  rdata2,

    output reg        we,
    output reg [1:0]  waddr,
    output reg [7:0]  wdata,

    output reg        branch,
    output reg [3:0]  branch_target
);

always @(*) begin
    we = 0;
    waddr = 2'b00;
    wdata = 8'd0;
    branch = 0;
    branch_target = 4'd0;

    if (is_li) begin
        we = 1;
        waddr = rd;
        wdata = {4'b0000, imm};
    end else if (is_add) begin
        we = 1;
        waddr = rd;
        wdata = rdata1 + rdata2;
    end else if (is_bne) begin
        if (rdata1 != rdata2) begin
            branch = 1;
            branch_target = addr1;
        end
    end
end

endmodule
