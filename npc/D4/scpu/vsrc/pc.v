module pc(
    input clk,
    input rst,
    input [31:0] return1,     // jal / jalr / branch 目标
    input [5:0]  optype,
    input        branch_taken,
    input        trap_en,     // ecall / mret，优先级最高
    input [31:0] trap_pc,     // ecall→mtvec，mret→mepc
    output reg [31:0] pc
);

always @(posedge clk or posedge rst) begin
    if (rst)
        pc <= 32'h8000_0000;
    else if (trap_en)
        pc <= trap_pc;
    else if ((optype == 6'b001100) || (optype == 6'b000001))
        pc <= return1;
    else if (branch_taken)
        pc <= return1;
    else
        pc <= pc + 4;
end
endmodule
