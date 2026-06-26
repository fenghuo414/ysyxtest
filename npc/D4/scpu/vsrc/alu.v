import "DPI-C" function void npc_trap(input int code, input int pc);
import "DPI-C" function void npc_illegal_inst(input int pc);
/* verilator lint_off UNOPTFLAT */
module alu(
    input clk,
    input rst,
    input [31:0] regs_out[0:31],
    input  [5:0]  optype,
    input  [31:0]  imm,
    input  [31:0]  rd1,
    input  [31:0]  rd2,
    input  [31:0]  pc,
    input  [31:0]  rdata,
    input  [4:0]   shamt,
    input  [31:0]  csr_rdata,   
    output reg [31:0]  data,
    output reg we,
    output reg wen,
    output reg [31:0] return1,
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
        6'b000000: begin // addi
            data = rd1 +imm;
            we = 1'b1;
            return1=0;
        end
        6'b000001: begin // jalr
            data = pc + 4;
            we = 1'b1;
            return1 = (rd1 + imm) & ~32'h1;
            branch_taken = 1'b1;
        end
        6'b000010: begin // add
            data = rd1+rd2;
            we = 1'b1;  
        end
        6'b000011: begin // liu
            data = imm ;
            we = 1'b1;  
        end
       6'b000100: begin // sw
            wdata = rd2;
            wen = 1'b1;  
            addr =rd1+imm;
            wmask =4'b1111;
            valid =1;
        end
        6'b000101: begin // lw
            data = rdata;
            addr =rd1+imm;
            rmask =4'b1111;
             we = 1'b1;
             valid =1;
        end
        6'b000110: begin // lbu
            data = {24'b0, rdata[7:0]};;
            addr =rd1+imm;
            rmask =4'b0001;
             we = 1'b1;
             valid =1;
        end
        6'b000111: begin // sb
            wdata = rd2;
            wen = 1'b1;  
            addr =rd1+imm;
            wmask =4'b0001;
            valid =1;
        end
        6'b001000: begin // ebreak
        end
        6'b001001: begin // beq
            return1 = pc + imm;
            branch_taken = (rd1 == rd2);
        end
        6'b001010: begin // bne
            return1 = pc + imm;
            branch_taken = (rd1 != rd2);
        end
        6'b001011: begin // auipc
            data = imm + pc;
            we = 1'b1;  
        end
        6'b001100: begin // jal
            data = pc + 4;
            we = 1'b1;
            return1 = imm + pc;
            branch_taken = 1'b1;
        end
        6'b001101: begin // sub
            data = rd1 - rd2;
            we = 1'b1;  
        end
        6'b001110: begin // sltiu
            data = (rd1 < imm) ? 32'd1 : 32'd0;
            we = 1'b1;  
        end
        6'b001111: begin // xor
            data = rd1 ^ rd2;
            we = 1'b1;  
        end
        6'b010000: begin // stlu
            data = rd1 < rd2 ? 32'd1 : 32'd0;
            we = 1'b1;  
        end
        6'b010001: begin // or
            data = rd1 | rd2;
            we = 1'b1;  
        end
        6'b010010: begin // slti
            data = ($signed(rd1) < $signed(imm)) ? 32'd1 : 32'd0;

            we = 1'b1;  
        end
        6'b010011: begin // srai
            data = $signed(rd1) >>> shamt;
            we = 1'b1;  
        end
        6'b010100: begin // sh
            addr = rd1 + imm;
            valid = 1;
            wen = 1'b1;
            wmask = 4'b0011;
            wdata = {16'b0, rd2[15:0]};
        end

        6'b010101: begin // and
            data = rd1 & rd2;
            we = 1'b1;  
        end
        6'b010110: begin // xori
            data = rd1 ^ imm;
            we = 1'b1;  
        end
        6'b010111: begin // andi
            data = rd1 & imm;
            we = 1'b1;  
        end
        6'b011000: begin // sll
            data = rd1 << rd2[4:0];
            we = 1'b1;  
        end
        6'b011001: begin // bge
            return1 = pc + imm;
            branch_taken = ($signed(rd1) >= $signed(rd2));
        end
        6'b011010: begin // srli
            data = rd1 >> shamt;
            we = 1'b1; 
        end
         6'b011011: begin // slli
            data = rd1 << shamt;
            we = 1'b1; 
        end
        6'b011100: begin // ori
            data = rd1 | imm;
            we = 1'b1; 
        end
        6'b011101: begin // blt
            return1 = pc + imm;
            branch_taken = ($signed(rd1) < $signed(rd2));
        end
        6'b011110: begin // bgeu
            return1 = pc + imm;
            branch_taken = (rd1 >= rd2);
        end
        6'b011111: begin // div
          we = 1'b1;
            if (rd2 == 0)
               data = 32'hFFFFFFFF;
            else if (rd1 == 32'h80000000 && rd2 == 32'hFFFFFFFF)
                data = 32'h80000000;
            else
               data = $signed(rd1) / $signed(rd2);
        end
        6'b100000: begin // rem
          we = 1'b1;
            if (rd2 == 0)
               data = rd1;
            else if (rd1 == 32'h80000000 && rd2 == 32'hFFFFFFFF)
                data = 0;
            else
               data = $signed(rd1) % $signed(rd2);
        end
        6'b100001: begin // slt
            data = ($signed(rd1) < $signed(rd2)) ? 32'd1 : 32'd0;
            we = 1'b1;  
        end
        6'b100010: begin // lh
            addr = rd1 + imm;
            valid = 1;
            we = 1'b1;
            rmask = 4'b0011;
            data  = {{16{rdata[15]}}, rdata[15:0]};
        end
        6'b100011: begin // lhu
            addr = rd1 + imm;
                valid = 1;
                we = 1'b1;
                rmask = 4'b0011;
                data  = {16'b0, rdata[15:0]};
        end
        6'b100100: begin // bltu
            return1 = pc + imm;
            branch_taken = (rd1 < rd2);
        end
        6'b100101: begin // sra
            data = $signed(rd1) >>> rd2[4:0];
            we = 1'b1;  
        end
        6'b100110: begin // srl
            data = rd1 >> rd2[4:0];
            we = 1'b1;  
        end
        6'b101011: begin // lb
            addr = rd1 + imm;
            valid = 1;
            we = 1'b1;
            rmask = 4'b0001;
            data = {{24{rdata[7]}}, rdata[7:0]};
        end
        6'b100111: begin // csrrs
            data = csr_rdata;
            we = 1'b1;
        end

        6'b101000: begin // csrrw
            data = csr_rdata;
            we = 1'b1;
        end






        default: begin
            data = 32'b0;
        end
    endcase
end

always @(posedge clk or posedge rst) begin
    if (rst) begin
    end else if (optype == 6'b001000) begin
        npc_trap(regs_out[10], pc);
    end else if (optype == 6'b111111) begin
        npc_illegal_inst(pc);
    end
end

endmodule
