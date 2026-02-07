module regfile (
    input clk,
    input rst,
    input we,
    input  [4:0] rs1,
    input  [4:0] rs2,
    input  [31:0] data,
    input  [4:0] rd,
    input  [3:0]  optype ,
    output [31:0] rd1,
    output [31:0] rd2,
    output [31:0] regs_out[0:31] 

);



    reg [31:0] regs [0:31]/* verilator public */ ;
    integer i;

    always @(posedge clk ) begin
     if (we &&(rd!= 0)) begin
            regs[rd] <= data;
        end
    end

    assign rd1 = (rs1 == 0) ? 32'b0 : regs[rs1];
    assign rd2 = (rs2 == 0) ? 32'b0 : regs[rs2];
 
    genvar j;
    generate
    for(j=0;j<32;j=j+1) begin
        assign regs_out[j] = regs[j];
    end
endgenerate
endmodule
