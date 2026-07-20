module pc(
    input clk,
    input rst,
    input [31:0] return1,  
    input        branch_taken,
    input        trap_en,    
    input [31:0] trap_pc,    
    output reg [31:0] pc
);

always @(posedge clk or posedge rst) begin
    if (rst)
        pc <= 32'h8000_0000;
    else if (trap_en)
        pc <= trap_pc;
    else if (branch_taken)
        pc <= return1;
    else
        pc <= pc + 4;
end
endmodule
