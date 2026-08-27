`include "cpu_defs.vh"

module IDU (
    input  wire [31:0] inst,

    output wire [4:0]  rd,
    output wire [4:0]  rs1,
    output wire [4:0]  rs2,
    output reg  [31:0] imm,

    output reg  [3:0]  alu_op,
    output reg  [1:0]  src1_sel,
    output reg  [1:0]  src2_sel,
    output reg  [1:0]  wb_sel,
    output reg         reg_we,
    output reg  [3:0]  branch_op,

    output reg         mem_valid,
    output reg         mem_we,
    output reg  [1:0]  mem_size,
    output reg         mem_unsigned,

    output reg  [1:0]  csr_cmd,
    output wire [11:0] csr_addr,
    output reg         ecall,
    output reg         ebreak,
    output reg         mret,
    output reg         illegal,

    output reg  [5:0]  optype
);

wire [6:0] opcode = inst[6:0];
wire [2:0] funct3 = inst[14:12];
wire [6:0] funct7 = inst[31:25];

wire [31:0] imm_i = {{20{inst[31]}}, inst[31:20]};
wire [31:0] imm_s = {{20{inst[31]}}, inst[31:25], inst[11:7]};
wire [31:0] imm_b = {{19{inst[31]}}, inst[31], inst[7],inst[30:25], inst[11:8], 1'b0};
wire [31:0] imm_u = {inst[31:12], 12'b0};
wire [31:0] imm_j = {{11{inst[31]}}, inst[31], inst[19:12], inst[20], inst[30:21], 1'b0};

assign rd       = inst[11:7];
assign rs1      = inst[19:15];
assign rs2      = inst[24:20];
assign csr_addr = inst[31:20];

always @(*) begin
    imm          = 32'b0;
    alu_op       = `ALU_NOP;
    src1_sel     = `SRC1_RS1;
    src2_sel     = `SRC2_RS2;
    wb_sel       = `WB_ALU;
    reg_we       = 1'b0;
    branch_op    = `BR_NONE;
    mem_valid    = 1'b0;
    mem_we       = 1'b0;
    mem_size     = `MEM_WORD;
    mem_unsigned = 1'b0;
    csr_cmd      = `CSR_NONE;
    ecall        = 1'b0;
    ebreak       = 1'b0;
    mret         = 1'b0;
    illegal      = 1'b1;
    optype       = `INST_ILLEGAL;

    case (opcode)
        7'b0010011: begin // OP-IMM
            imm      = imm_i;
            src2_sel = `SRC2_IMM;
            reg_we   = 1'b1;
            case (funct3)
                3'b000: begin alu_op = `ALU_ADD;  illegal = 1'b0; optype = `INST_ADDI;  end
                3'b010: begin alu_op = `ALU_SLT;  illegal = 1'b0; optype = `INST_SLTI;  end
                3'b011: begin alu_op = `ALU_SLTU; illegal = 1'b0; optype = `INST_SLTIU; end
                3'b100: begin alu_op = `ALU_XOR;  illegal = 1'b0; optype = `INST_XORI;  end
                3'b110: begin alu_op = `ALU_OR;   illegal = 1'b0; optype = `INST_ORI;   end
                3'b111: begin alu_op = `ALU_AND;  illegal = 1'b0; optype = `INST_ANDI;  end
                3'b001: begin
                    if (funct7 == 7'b0000000) begin
                        alu_op = `ALU_SLL; illegal = 1'b0; optype = `INST_SLLI;
                    end
                end
                3'b101: begin
                    if (funct7 == 7'b0000000) begin
                        alu_op = `ALU_SRL; illegal = 1'b0; optype = `INST_SRLI;
                    end
                    else if (funct7 == 7'b0100000) begin
                        alu_op = `ALU_SRA; illegal = 1'b0; optype = `INST_SRAI;
                    end
                end
                default: begin end
            endcase
        end

        7'b0110011: begin // OP / RV32M subset
            reg_we = 1'b1;
            case ({funct7, funct3})
                10'b0000000_000: begin alu_op = `ALU_ADD;  illegal = 1'b0; optype = `INST_ADD;  end
                10'b0100000_000: begin alu_op = `ALU_SUB;  illegal = 1'b0; optype = `INST_SUB;  end
                10'b0000000_010: begin alu_op = `ALU_SLT;  illegal = 1'b0; optype = `INST_SLT;  end
                10'b0000000_011: begin alu_op = `ALU_SLTU; illegal = 1'b0; optype = `INST_SLTU; end
                10'b0000000_100: begin alu_op = `ALU_XOR;  illegal = 1'b0; optype = `INST_XOR;  end
                10'b0000000_110: begin alu_op = `ALU_OR;   illegal = 1'b0; optype = `INST_OR;   end
                10'b0000000_111: begin alu_op = `ALU_AND;  illegal = 1'b0; optype = `INST_AND;  end
                10'b0000000_001: begin alu_op = `ALU_SLL;  illegal = 1'b0; optype = `INST_SLL;  end
                10'b0000000_101: begin alu_op = `ALU_SRL;  illegal = 1'b0; optype = `INST_SRL;  end
                10'b0100000_101: begin alu_op = `ALU_SRA;  illegal = 1'b0; optype = `INST_SRA;  end
                10'b0000001_100: begin alu_op = `ALU_DIV;  illegal = 1'b0; optype = `INST_DIV;  end
                10'b0000001_110: begin alu_op = `ALU_REM;  illegal = 1'b0; optype = `INST_REM;  end
                default: begin end
            endcase
        end

        7'b0110111: begin // LUI
            imm = imm_u; alu_op = `ALU_ADD; src1_sel = `SRC1_ZERO;
            src2_sel = `SRC2_IMM; reg_we = 1'b1;
            illegal = 1'b0; optype = `INST_LUI;
        end

        7'b0010111: begin // AUIPC
            imm = imm_u; alu_op = `ALU_ADD; src1_sel = `SRC1_PC;
            src2_sel = `SRC2_IMM; reg_we = 1'b1;
            illegal = 1'b0; optype = `INST_AUIPC;
        end

        7'b1101111: begin // JAL
            imm = imm_j; alu_op = `ALU_ADD; src1_sel = `SRC1_PC;
            src2_sel = `SRC2_FOUR; reg_we = 1'b1; branch_op = `BR_JAL;
            illegal = 1'b0; optype = `INST_JAL;
        end

        7'b1100111: begin // JALR
            if (funct3 == 3'b000) begin
                imm = imm_i; alu_op = `ALU_ADD; src1_sel = `SRC1_PC;
                src2_sel = `SRC2_FOUR; reg_we = 1'b1; branch_op = `BR_JALR;
                illegal = 1'b0; optype = `INST_JALR;
            end
        end

        7'b1100011: begin // BRANCH
            imm = imm_b;
            case (funct3)
                3'b000: begin branch_op = `BR_BEQ;  illegal = 1'b0; optype = `INST_BEQ;  end
                3'b001: begin branch_op = `BR_BNE;  illegal = 1'b0; optype = `INST_BNE;  end
                3'b100: begin branch_op = `BR_BLT;  illegal = 1'b0; optype = `INST_BLT;  end
                3'b101: begin branch_op = `BR_BGE;  illegal = 1'b0; optype = `INST_BGE;  end
                3'b110: begin branch_op = `BR_BLTU; illegal = 1'b0; optype = `INST_BLTU; end
                3'b111: begin branch_op = `BR_BGEU; illegal = 1'b0; optype = `INST_BGEU; end
                default: begin end
            endcase
        end

        7'b0000011: begin // LOAD
            imm = imm_i; alu_op = `ALU_ADD; src2_sel = `SRC2_IMM;
            wb_sel = `WB_MEM; reg_we = 1'b1; mem_valid = 1'b1;
            case (funct3)
                3'b000: begin mem_size = `MEM_BYTE; mem_unsigned = 1'b0; illegal = 1'b0; optype = `INST_LB;  end
                3'b001: begin mem_size = `MEM_HALF; mem_unsigned = 1'b0; illegal = 1'b0; optype = `INST_LH;  end
                3'b010: begin mem_size = `MEM_WORD; mem_unsigned = 1'b0; illegal = 1'b0; optype = `INST_LW;  end
                3'b100: begin mem_size = `MEM_BYTE; mem_unsigned = 1'b1; illegal = 1'b0; optype = `INST_LBU; end
                3'b101: begin mem_size = `MEM_HALF; mem_unsigned = 1'b1; illegal = 1'b0; optype = `INST_LHU; end
                default: begin end
            endcase
        end

        7'b0100011: begin // STORE
            imm = imm_s; alu_op = `ALU_ADD; src2_sel = `SRC2_IMM;
            mem_valid = 1'b1; mem_we = 1'b1;
            case (funct3)
                3'b000: begin mem_size = `MEM_BYTE; illegal = 1'b0; optype = `INST_SB; end
                3'b001: begin mem_size = `MEM_HALF; illegal = 1'b0; optype = `INST_SH; end
                3'b010: begin mem_size = `MEM_WORD; illegal = 1'b0; optype = `INST_SW; end
                default: begin end
            endcase
        end

        7'b1110011: begin // SYSTEM / CSR
            if (inst == 32'h0000_0073) begin
                ecall = 1'b1; illegal = 1'b0; optype = `INST_ECALL;
            end
            else if (inst == 32'h0010_0073) begin
                ebreak = 1'b1; illegal = 1'b0; optype = `INST_EBREAK;
            end
            else if (inst == 32'h3020_0073) begin
                mret = 1'b1; illegal = 1'b0; optype = `INST_MRET;
            end
            else begin
                wb_sel = `WB_CSR;
                reg_we = 1'b1;
                case (funct3)
                    3'b001: begin csr_cmd = `CSR_RW; illegal = 1'b0; optype = `INST_CSRRW; end
                    3'b010: begin csr_cmd = `CSR_RS; illegal = 1'b0; optype = `INST_CSRRS; end
                    default: begin end
                endcase
            end
        end
        default: begin end
    endcase
end

endmodule
