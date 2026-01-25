/* verilator lint_off DECLFILENAME */
module decoder(
    input  [7:0] instr,
    output reg is_add,
    output reg is_li,
    output reg is_bne,
    output reg over,
    output reg [1:0] rd,   
    output reg [1:0] rs1,  
    output reg [1:0] rs2,   
    output reg [3:0] imm,
    output reg [3:0] addr1
);

wire [1:0] opcode = instr[7:6];

always @(*) begin
   
    is_add = 0;
    is_li  = 0;
    is_bne = 0;
    over = 0;
    rd =0;
    rs1=0;
    rs2=0;
    imm=0;
    addr1=0;
    case(opcode)
        2'b00: begin
            is_add = 1;
            rd  = instr[5:4];
            rs1 = instr[3:2];
            rs2 = instr[1:0];
        end
        2'b10: begin
            is_li = 1;
            rd  = instr[5:4];
            imm = instr[3:0];
        end
        2'b11: begin
            is_bne = 1;
            addr1 = instr[5:2];
            rs2 = instr[1:0];
        end
        2'b01: begin
            over = 1;
            rd = instr[5:4];
        end
    endcase
end
endmodule
/* verilator lint_on DECLFILENAME */
