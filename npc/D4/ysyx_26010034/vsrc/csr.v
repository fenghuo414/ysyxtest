`include "cpu_defs.vh"

module csr (
    input  wire        clk,
    input  wire        rst,
    input  wire        commit_valid,
    input  wire [1:0]  csr_cmd,
    input  wire [11:0] csr_addr,
    input  wire [31:0] rs1_data,
    input  wire [31:0] pc,
    input  wire        ecall,
    input  wire        mret,

    output reg  [31:0] csr_rdata,
    output reg         trap_en,
    output reg  [31:0] trap_pc,

    output reg  [31:0] csr_mstatus,
    output reg  [31:0] csr_mepc,
    output reg  [31:0] csr_mcause,
    output reg  [31:0] csr_mtvec,
    output reg  [31:0] csr_mcycle,
    output reg  [31:0] csr_mcycleh
);

always @(*) begin
    case (csr_addr)
        12'hF11: csr_rdata = 32'h79737978; // mvendorid
       // 12'hF12: csr_rdata = 32'h018ce1b2; // marchid
        12'hF12: csr_rdata = 32'h26010034;
        12'hF13: csr_rdata = 32'b0; // mimpid
        12'hF14: csr_rdata = 32'b0; // mhartid
        12'h300: csr_rdata = csr_mstatus;
        12'h305: csr_rdata = csr_mtvec;
        12'h341: csr_rdata = csr_mepc;
        12'h342: csr_rdata = csr_mcause;
        12'hB00: csr_rdata = csr_mcycle;
        12'hB80: csr_rdata = csr_mcycleh;
        default: csr_rdata = 32'b0;
    endcase
end

always @(*) begin
    trap_en = commit_valid && (ecall || mret);
    trap_pc = ecall ? csr_mtvec : csr_mepc;
end

always @(posedge clk or posedge rst) begin
    if (rst) begin
        csr_mstatus <= 32'h0000_1800;
        csr_mepc    <= 32'b0;
        csr_mcause  <= 32'b0;
        csr_mtvec   <= 32'b0;
        csr_mcycle  <= 32'b0;
        csr_mcycleh <= 32'b0;
    end
    else begin
        if (commit_valid) begin
            case (csr_cmd)
                `CSR_RW: begin
                    case (csr_addr)
                        12'h300: csr_mstatus <= rs1_data;
                        12'h305: csr_mtvec   <= rs1_data;
                        12'h341: csr_mepc    <= rs1_data;
                        12'h342: csr_mcause  <= rs1_data;
                        default: begin end
                    endcase
                end

                `CSR_RS: begin
                    if (rs1_data != 32'b0) begin
                        case (csr_addr)
                            12'h300: csr_mstatus <= csr_mstatus | rs1_data;
                            12'h305: csr_mtvec   <= csr_mtvec   | rs1_data;
                            12'h341: csr_mepc    <= csr_mepc    | rs1_data;
                            12'h342: csr_mcause  <= csr_mcause  | rs1_data;
                            default: begin end
                        endcase
                    end
                end
                default: begin end
            endcase

            if (ecall) begin
                csr_mepc   <= pc;
                csr_mcause <= 32'd11;
            end
        end
        {csr_mcycleh, csr_mcycle} <=  {csr_mcycleh, csr_mcycle} + 64'd1;
    end
end

endmodule
