module regfile (
    input clk,
    input rst,
    input we,
    input  [3:0] rs1,
    input  [3:0] rs2,
    input  [31:0] data,
    input  [3:0] rd,
    input  [3:0]  optype ,
    output [31:0] rd1,
    output [31:0] rd2,
    output [31:0] regs_out[0:15] ,
    output reg [3:0]rdrd
);
   always @(*)begin
    rdrd = 32'b0;
    if(rd!=0)
        rdrd=rd;
    else if((optype==4'b0100)||(optype==4'b0111))
        rdrd=4'b0000;
    else
         rdrd=4'b0001;
    
   end


    reg [31:0] regs [0:15]/* verilator public */ ;
    integer i;

    always @(posedge clk or posedge rst) begin
        if (rst) begin
            for(i=0;i<16;i=i+1)
                regs[i] <= 32'd0;
        end
         else if (we &&(rdrd != 0)) begin
            regs[rdrd] <= data;
        end
    end

    assign rd1 = regs[rs1];
    assign rd2 = regs[rs2];
 
    genvar j;
    generate
    for(j=0;j<16;j=j+1) begin
        assign regs_out[j] = regs[j];
    end
endgenerate
endmodule
