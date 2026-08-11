`include "cpu_defs.vh"

module ALU (
    input  wire [3:0]  op,
    input  wire [31:0] src1,
    input  wire [31:0] src2,
    output reg  [31:0] result
);

always @(*) begin
    case (op)
        `ALU_ADD:  result = src1 + src2;
        `ALU_SUB:  result = src1 - src2;
        `ALU_SLT:  result = ($signed(src1) < $signed(src2)) ? 32'd1 : 32'd0;
        `ALU_SLTU: result = (src1 < src2) ? 32'd1 : 32'd0;
        `ALU_XOR:  result = src1 ^ src2;
        `ALU_OR:   result = src1 | src2;
        `ALU_AND:  result = src1 & src2;
        `ALU_SLL:  result = src1 << src2[4:0];
        `ALU_SRL:  result = src1 >> src2[4:0];
        `ALU_SRA:  result = $signed(src1) >>> src2[4:0];
        `ALU_DIV: begin
            if (src2 == 32'b0)
                result = 32'hffff_ffff;
            else if ((src1 == 32'h8000_0000) && (src2 == 32'hffff_ffff))
                result = 32'h8000_0000;
            else
                result = $signed(src1) / $signed(src2);
        end
        `ALU_REM: begin
            if (src2 == 32'b0)
                result = src1;
            else if ((src1 == 32'h8000_0000) && (src2 == 32'hffff_ffff))
                result = 32'b0;
            else
                result = $signed(src1) % $signed(src2);
        end
        default: result = 32'b0;
    endcase
end

endmodule
