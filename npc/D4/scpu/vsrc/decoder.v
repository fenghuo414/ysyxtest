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
wire [11:0] temp1 = inst[31:20];

always @(*) begin
    optype = 4'b1111; 
    rd =0;
    rs1=0;
    rs2=0;
    imm=0;
    case (opcode)
        7'b0010011: begin //addi
            case(funct3)
                3'b000: begin 
                    optype = 4'b0000;
                    rd = inst[10:7];
                    rs1 = inst[18:15];
                    imm = {{20{inst[31]}}, inst[31:20]};
                end
            endcase
        end
        7'b1100111: begin //jalr
            case(funct3)
                 3'b000: begin 
                    optype = 4'b0001;
                    rd = inst[10:7];
                    rs1 = inst[18:15];
                    imm = {{20{inst[31]}}, inst[31:20]};
                 end
            endcase
        end
        7'b0110011: begin //add
            case(funct3)
                 3'b000: begin 
                        case(funct7)
                            7'b0000000:begin
                                    optype = 4'b0010;
                                    rd = inst[10:7];
                                    rs1 = inst[18:15];
                                    rs2 = inst[23:20];
                            end
                        endcase            
                 end
            endcase
        end
        7'b0110111: begin //lui
                    optype = 4'b0011;
                    rd = inst[10:7];
                    imm = {inst[31:12], 12'b0};
        end
        7'b0100011: begin //sw
            case(funct3)
                 3'b010: begin
                    optype = 4'b0100;
                    rs1 = inst[18:15];
                    rs2 = inst[23:20];
                    imm = {inst[31:25],inst[11:7], 12'b0};
                    end
                3'b000: begin
                    optype = 4'b0111;
                    rs1 = inst[18:15];
                    rs2 = inst[23:20];
                    imm = {inst[31:25],inst[11:7], 12'b0};
                    end
            endcase
        end
         7'b0000011: begin //lw
            case(funct3)
                 3'b010: begin
                    optype = 4'b0101;
                    rs1 = inst[18:15];
                    rd = inst[10:7];
                    imm = {{20{inst[31]}}, inst[31:20]};
                    end
                3'b100: begin//lbu
                    optype = 4'b0110;
                    rs1 = inst[18:15];
                    rd = inst[10:7];
                    imm = {{20{inst[31]}}, inst[31:20]};
                    end           
            endcase
        end
       
       



    endcase
end
endmodule

