module regfile (
    input clk,
    input rst,
    input we,
    input  [3:0] rs1,
    input  [3:0] rs2,
    input  [31:0] data,
    input  [3:0] rd,

    output [31:0] rd1,
    output [31:0] rd2,
    output [31:0] x1
);

    reg [31:0] regs [0:15];
    integer i;

    always @(posedge clk or posedge rst) begin
        if (rst) begin
            for(i=0;i<16;i=i+1)
                regs[i] <= 32'd0;
        end else if (we &&(rd != 0)) begin
            regs[rd] <= data;
        end
    end

    assign rd1 = regs[rs1];
    assign rd2 = regs[rs2];
    assign x1 = regs[1];
endmodule
