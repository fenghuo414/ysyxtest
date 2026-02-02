module alu(
    input  [3:0]  optype,
    input  [3:0]  rd,
    input  [31:0]  imm,
    input  [31:0]  rd1,
    input  [31:0]  rd2,

    output reg [31:0]  data,
    output reg we
);
always @(*) begin
    case (optype)
        4'b0000: begin // addi
            data = rd1 + imm;
            we = 1'b1;
        end
        default: begin
            data = 32'b0;
        end
    endcase
end

endmodule
