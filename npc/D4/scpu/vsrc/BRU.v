`include "cpu_defs.vh"

module BRU (
    input  wire [3:0]  op,
    input  wire [31:0] pc,
    input  wire [31:0] rs1_data,
    input  wire [31:0] rs2_data,
    input  wire [31:0] imm,
    output reg          taken,
    output reg  [31:0] target
);

always @(*) begin
    taken  = 1'b0;
    target = 32'b0;

    case (op)
        `BR_BEQ: begin
            taken = (rs1_data == rs2_data);
            target = pc + imm;
        end
        `BR_BNE: begin
            taken = (rs1_data != rs2_data);
            target = pc + imm;
        end
        `BR_BLT: begin
            taken = ($signed(rs1_data) < $signed(rs2_data));
            target = pc + imm;
        end
        `BR_BGE: begin
            taken = ($signed(rs1_data) >= $signed(rs2_data));
            target = pc + imm;
        end
        `BR_BLTU: begin
            taken = (rs1_data < rs2_data);
            target = pc + imm;
        end
        `BR_BGEU: begin
            taken = (rs1_data >= rs2_data);
            target = pc + imm;
        end
        `BR_JAL: begin
            taken = 1'b1;
            target = pc + imm;
        end
        `BR_JALR: begin
            taken = 1'b1;
            target = (rs1_data + imm) & 32'hffff_fffe;
        end
        default: begin end
    endcase
end

endmodule
