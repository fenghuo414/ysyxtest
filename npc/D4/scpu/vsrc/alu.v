module alu(
    input clk,
    input  [3:0]  optype,
    input  [3:0]  rd,
    input  [31:0]  imm,
    input  [31:0]  rd1,
    input  [31:0]  rd2,
    input  [31:0]  pc,
    output reg [31:0]  data,
    output reg we,
    output reg [31:0]return1
);

always @(*) begin
    we=0;
    data=0;
    case (optype)
        4'b0000: begin // addi
            data = rd1 + imm;
            we = 1'b1;
            return1=0;
        end
        4'b0001: begin // jalr
            data = pc + 4;
            we = 1'b1;
            return1 = (rd1 + imm) & 32'hfffffffc;
        end
        default: begin
            data = 32'b0;
        end
    endcase
end

endmodule
