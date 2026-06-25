module csr (
    input         clk,
    input         rst,
    input  [5:0]  optype,
    input  [11:0] csr_addr,   // imm[11:0]，CSR 地址
    input  [31:0] rs1_data,   // rd1，用于 csrrs/csrrw 写入
    input  [31:0] pc,         // 用于 ecall 保存 mepc

    output reg [31:0] csr_rdata,   // 组合读，旧值写入 rd
    output reg        trap_en,     // ecall / mret 触发
    output reg [31:0] trap_pc,     // ecall→mtvec，mret→mepc

    // difftest 用
    output reg [31:0] csr_mstatus,
    output reg [31:0] csr_mepc,
    output reg [31:0] csr_mcause,
    output reg [31:0] csr_mtvec,
    output reg [31:0] csr_mcycle,
    output reg [31:0] csr_mcycleh
);

// ─── 组合读（返回旧值，供 rd 写回） ───────────────────────────
always @(*) begin
    case (csr_addr)
        12'hF11: csr_rdata = 32'b0;         // mvendorid
        12'hF12: csr_rdata = 32'b0;         // marchid
        12'hF13: csr_rdata = 32'b0;         // mimpid
        12'hF14: csr_rdata = 32'b0;         // mhartid
        12'h300: csr_rdata = csr_mstatus;
        12'h341: csr_rdata = csr_mepc;
        12'h342: csr_rdata = csr_mcause;
        12'h305: csr_rdata = csr_mtvec;
        12'hB00: csr_rdata = csr_mcycle;
        12'hB80: csr_rdata = csr_mcycleh;
        default: csr_rdata = 32'b0;
    endcase
end

// ─── trap 目标（组合，供 pc 模块使用） ────────────────────────
always @(*) begin
    trap_en = 1'b0;
    trap_pc = 32'b0;
    case (optype)
        6'b101001: begin trap_en = 1'b1; trap_pc = csr_mtvec; end  // ecall
        6'b101010: begin trap_en = 1'b1; trap_pc = csr_mepc;  end  // mret
    endcase
end

// ─── 时序写 ───────────────────────────────────────────────────
always @(posedge clk or posedge rst) begin
    if (rst) begin
        csr_mstatus <= 32'h00001800;  // MPP=11 (M-mode), per RISC-V privileged spec
        csr_mepc    <= 32'b0;
        csr_mcause  <= 32'b0;
        csr_mtvec   <= 32'b0;
        csr_mcycle  <= 32'b0;
        csr_mcycleh <= 32'b0;
    end else begin
        case (optype)
            6'b100111: begin // csrrs：CSR |= rs1（rs1==x0 时只读不写）
                if (rs1_data != 32'b0) begin
                    case (csr_addr)
                        12'h300: csr_mstatus <= csr_mstatus | rs1_data;
                        12'h341: csr_mepc    <= csr_mepc    | rs1_data;
                        12'h342: csr_mcause  <= csr_mcause  | rs1_data;
                        12'h305: csr_mtvec   <= csr_mtvec   | rs1_data;
                    endcase
                end
            end
            6'b101000: begin // csrrw：CSR = rs1
                case (csr_addr)
                    12'h300: csr_mstatus <= rs1_data;
                    12'h341: csr_mepc    <= rs1_data;
                    12'h342: csr_mcause  <= rs1_data;
                    12'h305: csr_mtvec   <= rs1_data;
                endcase
            end
            6'b101001: begin // ecall
                csr_mepc   <= pc;
                csr_mcause <= 32'd11;  // environment call from M-mode
            end
        endcase

        // mcycle 计数器每周期 +1
        {csr_mcycleh, csr_mcycle} <= {csr_mcycleh, csr_mcycle} + 64'd1;
    end
end

endmodule
