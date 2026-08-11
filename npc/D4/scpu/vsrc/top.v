`include "cpu_defs.vh"

module top(
    input clk,
    input rst,

    output [31:0] pc,
    output [31:0] regs_out[0:31],
    output [31:0] return1,
    output [31:0] data,
    output [31:0] imm,
    output [31:0] rd1,
    output        we,

    output        arvalid,
    output        arready,
    output [31:0] araddr,
    output [1:0]  arsize,
    output        rvalid,
    output        rready,
    output [31:0] rdata,
    output [1:0]  rresp,
    output        awvalid,
    output        awready,
    output [31:0] awaddr,
    output [1:0]  awsize,
    output        wvalid,
    output        wready,
    output [31:0] wdata,
    output [3:0]  wstrb,
    output        bvalid,
    output        bready,
    output [1:0]  bresp,
    output [5:0]  optype,
    output [31:0] inst,

    output reg        mcommit_valid,
    output reg        mcommit_wvalid,
    output reg [31:0] mcommit_pc,
    output reg [31:0] mcommit_addr,
    output reg [31:0] mcommit_wdata,
    output reg [3:0]  mcommit_wstrb,
    output reg [31:0] mcommit_rdata,

    output [31:0] csr_mstatus,
    output [31:0] csr_mepc,
    output [31:0] csr_mcause,
    output [31:0] csr_mtvec,
    output [31:0] csr_mcycle,
    output [31:0] csr_mcycleh
);

import "DPI-C" function void npc_trap(input int code, input int pc);
import "DPI-C" function void npc_illegal_inst(input int pc);

wire [1:0]  pc_choose;
wire [31:0] if_araddr;
wire        if_arvalid;
wire        if_arready;
wire [31:0] if_rdata;
wire [1:0]  if_rresp;
wire        if_rvalid;
wire        if_rready;
wire [31:0] if_inst_pc;
wire        if_inst_valid;
wire        if_inst_ready;
wire        if_inst_error;

wire [4:0]  rs1;
wire [4:0]  rs2;
wire [4:0]  rd;
wire [31:0] rd2;

wire [3:0]  dec_alu_op;
wire [1:0]  dec_src1_sel;
wire [1:0]  dec_src2_sel;
wire [1:0]  dec_wb_sel;
wire        dec_reg_we;
wire [3:0]  dec_branch_op;
wire        dec_mem_valid;
wire        dec_mem_we;
wire [1:0]  dec_mem_size;
wire        dec_mem_unsigned;
wire [1:0]  dec_csr_cmd;
wire [11:0] dec_csr_addr;
wire        dec_ecall;
wire        dec_ebreak;
wire        dec_mret;
wire        dec_illegal;

wire [31:0] alu_src1;
wire [31:0] alu_src2;
wire [31:0] alu_result;
wire        branch_taken;
wire [31:0] load_data;
wire        mem_access_valid;

wire [31:0] csr_rdata;
wire        trap_en;
wire [31:0] trap_pc;

wire instruction_fire;
wire instruction_commit;
wire        mem_op_valid;
wire        mem_op_done;
wire        rreq_valid;
wire        wreq_valid;


assign mem_op_valid = if_inst_valid && !if_inst_error && !dec_illegal && dec_mem_valid;
assign rreq_valid = mem_op_valid && !dec_mem_we;
assign wreq_valid = mem_op_valid && dec_mem_we;
assign if_inst_ready = !mem_op_valid || mem_op_done;
assign instruction_fire = if_inst_valid && if_inst_ready && !if_inst_error;
assign instruction_commit = instruction_fire && !dec_illegal;

assign pc_choose = trap_en ? 2'b00 :  (instruction_commit && branch_taken) ? 2'b01 : 2'b10;
assign alu_src1 = (dec_src1_sel == `SRC1_PC)   ? if_inst_pc : (dec_src1_sel == `SRC1_ZERO) ? 32'b0 : rd1;
assign alu_src2 = (dec_src2_sel == `SRC2_IMM)  ? imm : (dec_src2_sel == `SRC2_FOUR) ? 32'd4 : rd2;
assign data = (dec_wb_sel == `WB_MEM) ? load_data : (dec_wb_sel == `WB_CSR) ? csr_rdata : alu_result;

assign we = instruction_commit && dec_reg_we;
assign mem_access_valid = instruction_commit && dec_mem_valid;


IFU if0 (
    .clk        (clk),
    .rst        (rst),

    .pc_choose  (pc_choose),
    .trap_pc    (trap_pc),
    .redirect_pc(return1),

    .araddr     (if_araddr),
    .arvalid    (if_arvalid),
    .arready    (if_arready),

    .rdata      (if_rdata),
    .rvalid     (if_rvalid),
    .rresp      (if_rresp),
    .rready     (if_rready),

    .inst       (inst),
    .inst_pc    (if_inst_pc),
    .inst_valid (if_inst_valid),
    .inst_ready (if_inst_ready),
    .inst_error (if_inst_error),

    .pc         (pc)
);

rom rom0 (
    .clk     (clk),
    .rst     (rst),

    .araddr  (if_araddr),
    .arvalid (if_arvalid),
    .arready (if_arready),

    .rdata   (if_rdata),
    .rresp   (if_rresp),
    .rvalid  (if_rvalid),
    .rready  (if_rready)
);

IDU idu0 (
    .inst         (inst),
    .rd           (rd),
    .rs1          (rs1),
    .rs2          (rs2),
    .imm          (imm),
    .alu_op       (dec_alu_op),
    .src1_sel     (dec_src1_sel),
    .src2_sel     (dec_src2_sel),
    .wb_sel       (dec_wb_sel),
    .reg_we       (dec_reg_we),
    .branch_op    (dec_branch_op),
    .mem_valid    (dec_mem_valid),
    .mem_we       (dec_mem_we),
    .mem_size     (dec_mem_size),
    .mem_unsigned (dec_mem_unsigned),
    .csr_cmd      (dec_csr_cmd),
    .csr_addr     (dec_csr_addr),
    .ecall        (dec_ecall),
    .ebreak       (dec_ebreak),
    .mret         (dec_mret),
    .illegal      (dec_illegal),
    .optype       (optype)
);

regfile regfile0 (
    .clk      (clk),
    .rst      (rst),
    .we       (we),
    .rs1      (rs1),
    .rs2      (rs2),
    .data     (data),
    .rd       (rd),
    .rd1      (rd1),
    .rd2      (rd2),
    .regs_out (regs_out)
);

ALU alu0 (
    .op     (dec_alu_op),
    .src1   (alu_src1),
    .src2   (alu_src2),
    .result (alu_result)
);

BRU bru0 (
    .op       (dec_branch_op),
    .pc       (if_inst_pc),
    .rs1_data (rd1),
    .rs2_data (rd2),
    .imm      (imm),
    .taken    (branch_taken),
    .target   (return1)
);

LSU lsu0 (
    .clk            (clk),
    .rst            (rst),
    .rreq_valid     (rreq_valid),
    .wreq_valid     (wreq_valid),
    .size           (dec_mem_size),
    .load_unsigned  (dec_mem_unsigned),
    .effective_addr (alu_result),
    .store_data     (rd2),
    .op_done        (mem_op_done),
    .arvalid        (arvalid),
    .arready        (arready),
    .araddr         (araddr),
    .arsize         (arsize),
    .rvalid         (rvalid),
    .rready         (rready),
    .rdata          (rdata),
    .rresp          (rresp),
    .awvalid        (awvalid),
    .awready        (awready),
    .awaddr         (awaddr),
    .awsize         (awsize),
    .wvalid         (wvalid),
    .wready         (wready),
    .wdata          (wdata),
    .wstrb          (wstrb),
    .bvalid         (bvalid),
    .bready         (bready),
    .bresp          (bresp),
    .load_data      (load_data)
);

csr csr0 (
    .clk          (clk),
    .rst          (rst),
    .commit_valid (instruction_commit),
    .csr_cmd      (dec_csr_cmd),
    .csr_addr     (dec_csr_addr),
    .rs1_data     (rd1),
    .pc           (if_inst_pc),
    .ecall        (dec_ecall),
    .mret         (dec_mret),
    .csr_rdata    (csr_rdata),
    .trap_en      (trap_en),
    .trap_pc      (trap_pc),
    .csr_mstatus  (csr_mstatus),
    .csr_mepc     (csr_mepc),
    .csr_mcause   (csr_mcause),
    .csr_mtvec    (csr_mtvec),
    .csr_mcycle   (csr_mcycle),
    .csr_mcycleh  (csr_mcycleh)
);

memory memory0 (
    .clk     (clk),
    .rst     (rst),
    .arvalid (arvalid),
    .arready (arready),
    .araddr  (araddr),
    .arsize  (arsize),
    .rvalid  (rvalid),
    .rready  (rready),
    .rdata   (rdata),
    .rresp   (rresp),
    .awvalid (awvalid),
    .awready (awready),
    .awaddr  (awaddr),
    .awsize  (awsize),
    .wvalid  (wvalid),
    .wready  (wready),
    .wdata   (wdata),
    .wstrb   (wstrb),
    .bvalid  (bvalid),
    .bready  (bready),
    .bresp   (bresp)
);

always @(posedge clk or posedge rst) begin
    if (rst) begin
        mcommit_valid <= 1'b0;
        mcommit_wvalid <= 1'b0;
        mcommit_pc    <= 32'b0;
        mcommit_addr  <= 32'b0;
        mcommit_wdata <= 32'b0;
        mcommit_wstrb  <= 4'b0;
        mcommit_rdata <= 32'b0;
    end
    else begin
        mcommit_valid <= mem_access_valid;
        mcommit_wvalid <= mem_access_valid && dec_mem_we;
        mcommit_pc    <= if_inst_pc;
        mcommit_addr  <= dec_mem_we ? awaddr : araddr;
        mcommit_wdata <= wdata;
        mcommit_wstrb  <= wstrb;
        mcommit_rdata <= rdata;
    end
end

always @(posedge clk or posedge rst) begin
    if (rst) begin
    end
    else if (instruction_fire) begin
        if (dec_ebreak)
            npc_trap(regs_out[10], if_inst_pc);
        else if (dec_illegal)
            npc_illegal_inst(if_inst_pc);
    end
end

endmodule
