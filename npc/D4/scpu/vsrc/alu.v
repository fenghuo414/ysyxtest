module alu(
    input clk,
    input [31:0] regs_out[0:31] ,
    input  [3:0]  optype,
    input  [4:0]  rd,
    input  [31:0]  imm,
    input  [31:0]  rd1,
    input  [31:0]  rd2,
    input  [31:0]  pc,
    input      [31:0]  rdata,
    output reg [31:0]  data,
    output reg we,
    output reg wen,
    output reg [31:0]return1,
    output reg [31:0]  wdata,
    output reg [31:0]  addr,
    output reg [3:0]  wmask,
    output reg [3:0]  rmask,
    output reg valid,
    output reg branch_taken
);

always @(*) begin
    addr=32'h80000000;
    we=0;
    data=0;
    return1=0;
    wen=0;
    wmask = 0;
    wdata=0;
    
    rmask=0;
    valid =0;
    branch_taken = 0;
    case (optype)
        4'b0000: begin // addi
            data = rd1 + imm;
            we = 1'b1;
            return1=0;
        end
        4'b0001: begin // jalr
            data = pc + 4;
            we = 1'b1;
            return1 = (rd1 + imm) & ~32'h1;
        end
        4'b0010: begin // add
            data = rd1+rd2;
            we = 1'b1;  
        end
        4'b0011: begin // liu
            data = imm ;
            we = 1'b1;  
        end
       4'b0100: begin // sw
            wdata = rd2;
            wen = 1'b1;  
            addr =rd1+imm;
            wmask =4'b1111;
            valid =1;
        end
        4'b0101: begin // lw
            data = rdata;
            addr =rd1+imm;
            rmask =4'b1111;
             we = 1'b1;
             valid =1;
        end
        4'b0110: begin // lbu
            data = {24'b0, rdata[7:0]};;
            addr =rd1+imm;
            rmask =4'b0001;
             we = 1'b1;
             valid =1;
        end
        4'b0111: begin // sb
            wdata = rd2;
            wen = 1'b1;  
            addr =rd1+imm;
            wmask =4'b0001;
            valid =1;
        end
        4'b1000: begin // ebreak
           npc_trap(0,pc);
        end
        4'b1001: begin // beq
            return1 = pc + imm;
            branch_taken = (rd1 == rd2);
        end
        4'b1010: begin // bne
            return1 = pc + imm;
            branch_taken = (rd1 != rd2);
        end

        default: begin
            data = 32'b0;
        end
    endcase
end

endmodule
