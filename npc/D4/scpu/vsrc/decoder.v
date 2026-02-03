module decoder(
    input  [31:0] inst,
    output reg [3:0] optype,
 
    output reg [3:0] rd,   
    output reg [3:0] rs1,  
    output reg [3:0] rs2,   
    output reg [31:0] imm
);

wire [6:0] opcode = inst[6:0];
wire [2:0] funct3 = inst[14:12];
wire [6:0] funct7 = inst[31:25];

always @(*) begin
    optype = 4'b1111; 
    rd =0;
    rs1=0;
    rs2=0;
    imm=0;
    case (opcode)
        7'b0010011: begin 
            case(funct3)
                3'b000: begin 
                    optype = 4'b0000;
                    rd = inst[10:7];
                    rs1 = inst[18:15];
                    imm = {{20{inst[31]}}, inst[31:20]};
                end
            endcase
        end
        7'b1100111: begin 
            case(funct3)
                 3'b000: begin 
                    optype = 4'b0001;
                    rd = inst[10:7];
                    rs1 = inst[18:15];
                    imm = {{20{inst[31]}}, inst[31:20]};
                 end
            endcase
        end
    endcase
end
endmodule

