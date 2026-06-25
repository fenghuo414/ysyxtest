module decoder(
    input  [31:0] inst,
    output reg [5:0] optype,
 
    output reg [4:0] rd,   
    output reg [4:0] rs1,  
    output reg [4:0] rs2,   
    output reg [31:0] imm,
    output reg [4:0] shamt
);

wire [6:0] opcode = inst[6:0];
wire [2:0] funct3 = inst[14:12];
wire [6:0] funct7 = inst[31:25];
wire [11:0] temp1 = inst[31:20];

always @(*) begin
    optype = 6'b111111;
    rd =0;
    rs1=0;
    rs2=0;
    imm=0;
    shamt=0;
    case (opcode)
        7'b0010011: begin //addi
            case(funct3)
                3'b000: begin 
                    optype = 6'b000000;
                    rd = inst[11:7];
                    rs1 = inst[19:15];
                    imm = {{20{inst[31]}}, inst[31:20]};
                end
                3'b110: begin //ori
                    optype = 6'b011100;
                    rd = inst[11:7];
                    rs1 = inst[19:15];
                    imm = {{20{inst[31]}}, inst[31:20]};
                end
                3'b011: begin //sltiu
                    optype = 6'b001110;
                    rd = inst[11:7];
                    rs1 = inst[19:15];
                    imm = {{20{inst[31]}}, inst[31:20]};
                end
                 3'b010: begin //slti
                    optype = 6'b010010;
                    rd = inst[11:7];
                    rs1 = inst[19:15];
                    imm = {{20{inst[31]}}, inst[31:20]};
                end
                3'b111: begin //andi
                    optype = 6'b010111;
                    rd = inst[11:7];
                    rs1 = inst[19:15];
                    imm = {{20{inst[31]}}, inst[31:20]};
                end
                3'b101: begin 
                        case(funct7)
                            7'b0100000:begin//srai
                                    optype = 6'b010011;
                                    rd = inst[11:7];
                                    rs1 = inst[19:15];
                                    shamt = inst[24:20];
                            end
                            7'b0000000:begin//srli
                                    optype = 6'b011010;
                                    rd = inst[11:7];
                                    rs1 = inst[19:15];
                                    shamt = inst[24:20];
                            end
                        endcase
                end
                3'b100: begin //xori
                                    optype = 6'b010110;
                                    rd = inst[11:7];
                                    rs1 = inst[19:15];
                                    imm = {{20{inst[31]}}, inst[31:20]};
                end
                3'b001: begin 
                        case(funct7)
                            7'b0000000:begin//slli
                                    optype = 6'b011011;
                                    rd = inst[11:7];
                                    rs1 = inst[19:15];
                                    shamt = inst[24:20];
                            end
                        endcase
                end

            endcase
        end
        7'b1100111: begin //jalr
            case(funct3)
                 3'b000: begin 
                    optype = 6'b000001;
                    rd = inst[11:7];
                    rs1 = inst[19:15];
                    imm = {{20{inst[31]}}, inst[31:20]};
                 end
            endcase
        end
        7'b0110011: begin 
            case(funct3)
                 3'b000: begin 
                        case(funct7)
                            7'b0000000:begin//add
                                    optype = 6'b000010;
                                    rd = inst[11:7];
                                    rs1 = inst[19:15];
                                    rs2 = inst[24:20];
                            end
                            7'b0100000:begin//sub
                                    optype = 6'b001101;
                                    rd = inst[11:7];
                                    rs1 = inst[19:15];
                                    rs2 = inst[24:20];
                            end
                        endcase            
                 end
                 3'b100: begin 
                        case(funct7)
                            7'b0000000:begin//xor
                                    optype = 6'b001111;
                                    rd = inst[11:7];
                                    rs1 = inst[19:15];
                                    rs2 = inst[24:20];
                            end
                            7'b0000001:begin//xor
                                    optype = 6'b011111;
                                    rd = inst[11:7];
                                    rs1 = inst[19:15];
                                    rs2 = inst[24:20];
                            end
                        endcase            
                 end
                 3'b011: begin 
                        case(funct7)
                            7'b0000000:begin//stlu
                                    optype = 6'b010000;
                                    rd = inst[11:7];
                                    rs1 = inst[19:15];
                                    rs2 = inst[24:20];
                            end
                        endcase            
                 end
                 3'b110: begin 
                        case(funct7)
                            7'b0000000:begin//or
                                    optype = 6'b010001;
                                    rd = inst[11:7];
                                    rs1 = inst[19:15];
                                    rs2 = inst[24:20];
                            end
                            7'b0000001:begin//rem
                                    optype = 6'b100000;
                                    rd = inst[11:7];
                                    rs1 = inst[19:15];
                                    rs2 = inst[24:20];
                            end
                        endcase            
                 end
                 3'b111: begin 
                        case(funct7)
                            7'b0000000:begin//and
                                    optype = 6'b010101;
                                    rd = inst[11:7];
                                    rs1 = inst[19:15];
                                    rs2 = inst[24:20];
                            end
                        endcase            
                 end
                 3'b001: begin 
                        case(funct7)
                            7'b0000000:begin//sll
                                    optype = 6'b011000;
                                    rd = inst[11:7];
                                    rs1 = inst[19:15];
                                    rs2 = inst[24:20];
                            end
                        endcase            
                 end
                 3'b010: begin 
                        case(funct7)
                            7'b0000000:begin//stl
                                    optype = 6'b100001;
                                    rd = inst[11:7];
                                    rs1 = inst[19:15];
                                    rs2 = inst[24:20];
                            end
                        endcase            
                 end
                 3'b101: begin 
                        case(funct7)
                            7'b0100000:begin//sra
                                    optype = 6'b100101;
                                    rd = inst[11:7];
                                    rs1 = inst[19:15];
                                    rs2 = inst[24:20];
                            end
                            7'b0000000:begin//sra
                                    optype = 6'b100110;
                                    rd = inst[11:7];
                                    rs1 = inst[19:15];
                                    rs2 = inst[24:20];
                            end
                        endcase            
                 end
            endcase
        end
        7'b0110111: begin //lui
                    optype = 6'b000011;
                    rd = inst[11:7];
                    imm = {inst[31:12], 12'b0};
        end
        7'b0100011: begin //sw
            case(funct3)
                 3'b010: begin
                    optype = 6'b000100;
                    rs1 = inst[19:15];
                    rs2 = inst[24:20];
                    imm ={{20{inst[31]}}, inst[31:25], inst[11:7]};
                    end
                3'b000: begin  //sb
                    optype = 6'b000111;
                    rs1 = inst[19:15];
                    rs2 = inst[24:20];
                    imm = {{20{inst[31]}}, inst[31:25], inst[11:7]};
                    end
                3'b001: begin  //sh
                    optype = 6'b010100;
                    rs1 = inst[19:15];
                    rs2 = inst[24:20];
                    imm = {{20{inst[31]}}, inst[31:25], inst[11:7]};
                    end
            endcase
        end
         7'b0000011: begin //lw
            case(funct3)
                 3'b010: begin
                    optype = 6'b000101;
                    rs1 = inst[19:15];
                    rd = inst[11:7];
                    imm = {{20{inst[31]}}, inst[31:20]};
                    end
                3'b000: begin//lb
                    optype = 6'b101011;
                    rs1 = inst[19:15];
                    rd = inst[11:7];
                    imm = {{20{inst[31]}}, inst[31:20]};
                    end
                3'b100: begin//lbu
                    optype = 6'b000110;
                    rs1 = inst[19:15];
                    rd = inst[11:7];
                    imm = {{20{inst[31]}}, inst[31:20]};
                    end
                3'b001: begin//lh
                    optype = 6'b100010;
                    rs1 = inst[19:15];
                    rd = inst[11:7];
                    imm = {{20{inst[31]}}, inst[31:20]};
                    end  
                3'b101: begin//lhu
                    optype = 6'b100011;
                    rs1 = inst[19:15];
                    rd = inst[11:7];
                    imm = {{20{inst[31]}}, inst[31:20]};
                    end          
            endcase
        end
        7'b1100011: begin // branch
            case (funct3)
                3'b000: begin // beq
                    optype = 6'b001001;
                    rs1 = inst[19:15];
                    rs2 = inst[24:20];
                    imm = {{19{inst[31]}}, inst[31], inst[7], inst[30:25], inst[11:8], 1'b0};
                end
                3'b001: begin // bne
                    optype = 6'b001010;
                    rs1 = inst[19:15];
                    rs2 = inst[24:20];
                    imm = {{19{inst[31]}}, inst[31], inst[7], inst[30:25], inst[11:8], 1'b0};
                end
                3'b101: begin // bge
                    optype = 6'b011001;
                    rs1 = inst[19:15];
                    rs2 = inst[24:20];
                    imm = {{19{inst[31]}}, inst[31], inst[7], inst[30:25], inst[11:8], 1'b0};
                end
                3'b100: begin // blt
                    optype = 6'b011101;
                    rs1 = inst[19:15];
                    rs2 = inst[24:20];
                    imm = {{19{inst[31]}}, inst[31], inst[7], inst[30:25], inst[11:8], 1'b0};
                end
                3'b111: begin // bgeu
                    optype = 6'b011110;
                    rs1 = inst[19:15];
                    rs2 = inst[24:20];
                    imm = {{19{inst[31]}}, inst[31], inst[7], inst[30:25], inst[11:8], 1'b0};
                end
                3'b110: begin // bltu
                    optype = 6'b100100;
                    rs1 = inst[19:15];
                    rs2 = inst[24:20];
                    imm = {{19{inst[31]}}, inst[31], inst[7], inst[30:25], inst[11:8], 1'b0};
                end
            endcase
        end
        7'b0010111: begin //auipc
                    optype = 6'b001011;
                    rd = inst[11:7];
                    imm = {inst[31:12], 12'b0};
        end
        7'b1101111: begin //jal
                    optype = 6'b001100;
                    rd = inst[11:7];
                    imm = {{11{inst[31]}}, inst[31], inst[19:12], inst[20], inst[30:21], 1'b0};
        end
        7'b1110011: begin
            case (funct3)
                3'b001: begin // csrrw
                    optype = 6'b101000;
                    rd = inst[11:7];
                    rs1 = inst[19:15];
                    imm = {20'b0, inst[31:20]};
                end
                3'b010: begin // csrrs
                    optype = 6'b100111;
                    rd = inst[11:7];
                    rs1 = inst[19:15];
                    imm = {20'b0, inst[31:20]};
                end
                3'b000: begin
                    if (inst[31:20] == 12'h000) begin // ecall
                        optype = 6'b101001;
                    end else if (inst[31:20] == 12'h001) begin // ebreak
                        optype = 6'b001000;
                    end else if (inst[31:20] == 12'h302) begin // mret
                        optype = 6'b101010;
                    end
                end
            endcase
        end
       



    endcase
end
endmodule

