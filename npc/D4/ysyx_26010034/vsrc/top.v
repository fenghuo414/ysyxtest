`include "cpu_defs.vh"

module top (
    input clk,
    input rst,

    input         io_master_awready,
    output        io_master_awvalid,
    output [31:0] io_master_awaddr,
    output [3:0]  io_master_awid,
    output [7:0]  io_master_awlen,
    output [2:0]  io_master_awsize,
    output [1:0]  io_master_awburst,
    input         io_master_wready,
    output        io_master_wvalid,
    output [31:0] io_master_wdata,
    output [3:0]  io_master_wstrb,
    output        io_master_wlast,
    output        io_master_bready,
    input         io_master_bvalid,
    input  [1:0]  io_master_bresp,
    input  [3:0]  io_master_bid,
    input         io_master_arready,
    output        io_master_arvalid,
    output [31:0] io_master_araddr,
    output [3:0]  io_master_arid,
    output [7:0]  io_master_arlen,
    output [2:0]  io_master_arsize,
    output [1:0]  io_master_arburst,
    output        io_master_rready,
    input         io_master_rvalid,
    input  [1:0]  io_master_rresp,
    input  [31:0] io_master_rdata,
    input         io_master_rlast,
    input  [3:0]  io_master_rid,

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

    output reg        commit_valid,
    output reg [31:0] commit_pc,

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
import "DPI-C" function void rom_trace_fetch(input int pc, input int inst);
import "DPI-C" function void npc_commit(
    input int commit_pc,
    input int commit_npc,
    input int skip_ref,
    input int gpr0,  input int gpr1,  input int gpr2,  input int gpr3,
    input int gpr4,  input int gpr5,  input int gpr6,  input int gpr7,
    input int gpr8,  input int gpr9,  input int gpr10, input int gpr11,
    input int gpr12, input int gpr13, input int gpr14, input int gpr15,
    input int gpr16, input int gpr17, input int gpr18, input int gpr19,
    input int gpr20, input int gpr21, input int gpr22, input int gpr23,
    input int gpr24, input int gpr25, input int gpr26, input int gpr27,
    input int gpr28, input int gpr29, input int gpr30, input int gpr31
);

wire [1:0]  pc_choose;
wire [31:0] ifu_araddr;
wire        ifu_arvalid;
wire        ifu_arready;
wire [31:0] ifu_rdata;
wire [1:0]  ifu_rresp;
wire        ifu_rvalid;
wire        ifu_rready;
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
wire [31:0] ifu_trap_pc;

wire instruction_fire;
wire instruction_commit;
wire [31:0] instruction_npc;
wire        instruction_skip_ref;
wire        instruction_access_fault;
wire        data_read_access_fault;
wire        data_write_access_fault;
wire        access_fault;
wire        mem_op_valid;
wire        mem_op_done;
wire        rreq_valid;
wire        wreq_valid;

wire        lsu_arvalid;
wire        lsu_arready;
wire [31:0] lsu_araddr;
wire [1:0]  lsu_arsize;
wire        lsu_rvalid;
wire        lsu_rready;
wire [31:0] lsu_rdata;
wire [1:0]  lsu_rresp;
wire        lsu_awvalid;
wire        lsu_awready;
wire [31:0] lsu_awaddr;
wire [1:0]  lsu_awsize;
wire        lsu_wvalid;
wire        lsu_wready;
wire [31:0] lsu_wdata;
wire [3:0]  lsu_wstrb;
wire        lsu_bvalid;
wire        lsu_bready;
wire [1:0]  lsu_bresp;

wire        mem_arvalid;
wire        mem_arready;
wire [31:0] mem_araddr;
wire [1:0]  mem_arsize;
wire        mem_rvalid;
wire        mem_rready;
wire [31:0] mem_rdata;
wire [1:0]  mem_rresp;
wire        mem_awvalid;
wire        mem_awready;
wire [31:0] mem_awaddr;
wire [1:0]  mem_awsize;
wire        mem_wvalid;
wire        mem_wready;
wire [31:0] mem_wdata;
wire [3:0]  mem_wstrb;
wire        mem_bvalid;
wire        mem_bready;
wire [1:0]  mem_bresp;

wire        clint_arvalid;
wire        clint_arready;
wire [31:0] clint_araddr;
wire [1:0]  clint_arsize;
wire        clint_rvalid;
wire        clint_rready;
wire [31:0] clint_rdata;
wire [1:0]  clint_rresp;
wire        clint_awvalid;
wire        clint_awready;
wire [31:0] clint_awaddr;
wire [1:0]  clint_awsize;
wire        clint_wvalid;
wire        clint_wready;
wire [31:0] clint_wdata;
wire [3:0]  clint_wstrb;
wire        clint_bvalid;
wire        clint_bready;
wire [1:0]  clint_bresp;

wire soc_read_is_clint;
wire soc_write_is_clint;
reg  soc_read_to_clint;
reg  soc_write_to_clint;

reg  [31:0] commit_npc;
reg         commit_skip_ref;

assign soc_read_is_clint = ((mem_araddr & 32'hffff_fffc) == `SOC_CLINT_MTIME_LO) ||
                           ((mem_araddr & 32'hffff_fffc) == `SOC_CLINT_MTIME_HI);
assign soc_write_is_clint = ((mem_awaddr & 32'hffff_fffc) == `SOC_CLINT_MTIME_LO) ||
                            ((mem_awaddr & 32'hffff_fffc) == `SOC_CLINT_MTIME_HI);


assign mem_op_valid = if_inst_valid && !if_inst_error && !dec_illegal && dec_mem_valid;
assign rreq_valid = mem_op_valid && !dec_mem_we;
assign wreq_valid = mem_op_valid && dec_mem_we;
assign if_inst_ready = !mem_op_valid || mem_op_done;
assign instruction_access_fault = if_inst_valid && if_inst_error;
assign data_read_access_fault = lsu_rvalid && lsu_rready &&
                                (lsu_rresp != `AXI_RESP_OKAY);
assign data_write_access_fault = lsu_bvalid && lsu_bready &&
                                 (lsu_bresp != `AXI_RESP_OKAY);
assign access_fault = instruction_access_fault ||
                      data_read_access_fault ||
                      data_write_access_fault;
assign instruction_fire = if_inst_valid && if_inst_ready &&
                          !if_inst_error && !access_fault;
assign instruction_commit = instruction_fire && !dec_illegal;

// DiffTest executes normal MROM/SRAM accesses in NEMU.  Devices (UART,
// CLINT, and any other SoC MMIO address) are synchronized from the DUT
// instead because their behavior is provided by ysyxSoC rather than NEMU.
assign instruction_skip_ref = dec_mem_valid &&
                              !((alu_result >= 32'h2000_0000) &&
                                (alu_result <  32'h2000_1000)) &&
                              !((alu_result >= 32'h0f00_0000) &&
                                (alu_result <  32'h0f00_2000));

assign instruction_npc = trap_en ? trap_pc :
                         branch_taken ? return1 :
                         (if_inst_pc + 32'd4);

assign ifu_trap_pc = access_fault ? 32'b0 : trap_pc;
assign pc_choose = access_fault ? 2'b00 :
                   trap_en ? 2'b00 :
                   (instruction_commit && branch_taken) ? 2'b01 : 2'b10;
assign alu_src1 = (dec_src1_sel == `SRC1_PC)   ? if_inst_pc : (dec_src1_sel == `SRC1_ZERO) ? 32'b0 : rd1;
assign alu_src2 = (dec_src2_sel == `SRC2_IMM)  ? imm : (dec_src2_sel == `SRC2_FOUR) ? 32'd4 : rd2;
assign data = (dec_wb_sel == `WB_MEM) ? load_data : (dec_wb_sel == `WB_CSR) ? csr_rdata : alu_result;

assign we = instruction_commit && dec_reg_we;
assign mem_access_valid = instruction_commit && dec_mem_valid;

// In SoC mode only the CLINT remains inside the CPU. Every other address is
// forwarded to ysyxSoC through the external AXI4 master port.
assign mem_arready = soc_read_is_clint ? clint_arready : io_master_arready;
assign mem_rvalid  = soc_read_to_clint ? clint_rvalid : io_master_rvalid;
assign mem_rdata   = soc_read_to_clint ? clint_rdata : io_master_rdata;
assign mem_rresp   = soc_read_to_clint ? clint_rresp : io_master_rresp;
assign mem_awready = soc_write_is_clint ? clint_awready : io_master_awready;
assign mem_wready  = soc_write_is_clint ? clint_wready : io_master_wready;
assign mem_bvalid  = soc_write_to_clint ? clint_bvalid : io_master_bvalid;
assign mem_bresp   = soc_write_to_clint ? clint_bresp : io_master_bresp;

// The current core issues one beat per request. These are legal AXI4
// transactions with LEN=0; IDs are fixed because only one request can be
// outstanding on each direction.
assign io_master_awvalid = mem_awvalid && !soc_write_is_clint;
assign io_master_awaddr  = mem_awaddr;
assign io_master_awid    = 4'b0;
assign io_master_awlen   = 8'b0;
assign io_master_awsize  = {1'b0, mem_awsize};
assign io_master_awburst = 2'b01;
assign io_master_wvalid  = mem_wvalid && !soc_write_is_clint;
assign io_master_wdata   = mem_wdata;
assign io_master_wstrb   = mem_wstrb;
assign io_master_wlast   = 1'b1;
assign io_master_bready  = mem_bready && !soc_write_to_clint;

assign io_master_arvalid = mem_arvalid && !soc_read_is_clint;
assign io_master_araddr  = mem_araddr;
assign io_master_arid    = 4'b0;
assign io_master_arlen   = 8'b0;
assign io_master_arsize  = {1'b0, mem_arsize};
assign io_master_arburst = 2'b01;
assign io_master_rready  = mem_rready && !soc_read_to_clint;

assign arvalid = mem_arvalid;
assign arready = mem_arready;
assign araddr  = mem_araddr;
assign arsize  = mem_arsize;
assign rvalid  = mem_rvalid;
assign rready  = mem_rready;
assign rdata   = mem_rdata;
assign rresp   = mem_rresp;
assign awvalid = mem_awvalid;
assign awready = mem_awready;
assign awaddr  = mem_awaddr;
assign awsize  = mem_awsize;
assign wvalid  = mem_wvalid;
assign wready  = mem_wready;
assign wdata   = mem_wdata;
assign wstrb   = mem_wstrb;
assign bvalid  = mem_bvalid;
assign bready  = mem_bready;
assign bresp   = mem_bresp;


IFU if0 (
    .clk        (clk),
    .rst        (rst),

    .pc_choose  (pc_choose),
    .trap_pc    (ifu_trap_pc),
    .redirect_pc(return1),

    .araddr     (ifu_araddr),
    .arvalid    (ifu_arvalid),
    .arready    (ifu_arready),

    .rdata      (ifu_rdata),
    .rvalid     (ifu_rvalid),
    .rresp      (ifu_rresp),
    .rready     (ifu_rready),

    .inst       (inst),
    .inst_pc    (if_inst_pc),
    .inst_valid (if_inst_valid),
    .inst_ready (if_inst_ready),
    .inst_error (if_inst_error),

    .pc         (pc)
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
    .arvalid        (lsu_arvalid),
    .arready        (lsu_arready),
    .araddr         (lsu_araddr),
    .arsize         (lsu_arsize),
    .rvalid         (lsu_rvalid),
    .rready         (lsu_rready),
    .rdata          (lsu_rdata),
    .rresp          (lsu_rresp),
    .awvalid        (lsu_awvalid),
    .awready        (lsu_awready),
    .awaddr         (lsu_awaddr),
    .awsize         (lsu_awsize),
    .wvalid         (lsu_wvalid),
    .wready         (lsu_wready),
    .wdata          (lsu_wdata),
    .wstrb          (lsu_wstrb),
    .bvalid         (lsu_bvalid),
    .bready         (lsu_bready),
    .bresp          (lsu_bresp),
    .load_data      (load_data)
);

arbiter arbiter0 (
    .clk         (clk),
    .rst         (rst),

    .ifu_arvalid (ifu_arvalid),
    .ifu_arready (ifu_arready),
    .ifu_araddr  (ifu_araddr),
    .ifu_rvalid  (ifu_rvalid),
    .ifu_rready  (ifu_rready),
    .ifu_rdata   (ifu_rdata),
    .ifu_rresp   (ifu_rresp),

    .lsu_arvalid (lsu_arvalid),
    .lsu_arready (lsu_arready),
    .lsu_araddr  (lsu_araddr),
    .lsu_arsize  (lsu_arsize),
    .lsu_rvalid  (lsu_rvalid),
    .lsu_rready  (lsu_rready),
    .lsu_rdata   (lsu_rdata),
    .lsu_rresp   (lsu_rresp),

    .lsu_awvalid (lsu_awvalid),
    .lsu_awready (lsu_awready),
    .lsu_awaddr  (lsu_awaddr),
    .lsu_awsize  (lsu_awsize),
    .lsu_wvalid  (lsu_wvalid),
    .lsu_wready  (lsu_wready),
    .lsu_wdata   (lsu_wdata),
    .lsu_wstrb   (lsu_wstrb),
    .lsu_bvalid  (lsu_bvalid),
    .lsu_bready  (lsu_bready),
    .lsu_bresp   (lsu_bresp),

    .mem_arvalid (mem_arvalid),
    .mem_arready (mem_arready),
    .mem_araddr  (mem_araddr),
    .mem_arsize  (mem_arsize),
    .mem_rvalid  (mem_rvalid),
    .mem_rready  (mem_rready),
    .mem_rdata   (mem_rdata),
    .mem_rresp   (mem_rresp),

    .mem_awvalid (mem_awvalid),
    .mem_awready (mem_awready),
    .mem_awaddr  (mem_awaddr),
    .mem_awsize  (mem_awsize),
    .mem_wvalid  (mem_wvalid),
    .mem_wready  (mem_wready),
    .mem_wdata   (mem_wdata),
    .mem_wstrb   (mem_wstrb),
    .mem_bvalid  (mem_bvalid),
    .mem_bready  (mem_bready),
    .mem_bresp   (mem_bresp)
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

assign clint_arvalid = mem_arvalid && soc_read_is_clint;
assign clint_araddr  = mem_araddr;
assign clint_arsize  = mem_arsize;
assign clint_rready  = mem_rready && soc_read_to_clint;
assign clint_awvalid = mem_awvalid && soc_write_is_clint;
assign clint_awaddr  = mem_awaddr;
assign clint_awsize  = mem_awsize;
assign clint_wvalid  = mem_wvalid && soc_write_is_clint;
assign clint_wdata   = mem_wdata;
assign clint_wstrb   = mem_wstrb;
assign clint_bready  = mem_bready && soc_write_to_clint;

clint #(
    .MTIME_LO_ADDR (`SOC_CLINT_MTIME_LO),
    .MTIME_HI_ADDR (`SOC_CLINT_MTIME_HI)
) clint0 (
    .clk     (clk),
    .rst     (rst),
    .arvalid (clint_arvalid),
    .arready (clint_arready),
    .araddr  (clint_araddr),
    .arsize  (clint_arsize),
    .rvalid  (clint_rvalid),
    .rready  (clint_rready),
    .rdata   (clint_rdata),
    .rresp   (clint_rresp),
    .awvalid (clint_awvalid),
    .awready (clint_awready),
    .awaddr  (clint_awaddr),
    .awsize  (clint_awsize),
    .wvalid  (clint_wvalid),
    .wready  (clint_wready),
    .wdata   (clint_wdata),
    .wstrb   (clint_wstrb),
    .bvalid  (clint_bvalid),
    .bready  (clint_bready),
    .bresp   (clint_bresp)
);

always @(posedge clk or posedge rst) begin
    if (rst) begin
        soc_read_to_clint  <= 1'b0;
        soc_write_to_clint <= 1'b0;
    end
    else begin
        if (mem_arvalid && mem_arready)
            soc_read_to_clint <= soc_read_is_clint;
        if (mem_awvalid && mem_awready)
            soc_write_to_clint <= soc_write_is_clint;
    end
end

always @(posedge clk or posedge rst) begin
    if (rst) begin
        commit_valid  <= 1'b0;
        commit_pc     <= 32'b0;
        commit_npc    <= 32'b0;
        commit_skip_ref <= 1'b0;
        mcommit_valid <= 1'b0;
        mcommit_wvalid <= 1'b0;
        mcommit_pc    <= 32'b0;
        mcommit_addr  <= 32'b0;
        mcommit_wdata <= 32'b0;
        mcommit_wstrb  <= 4'b0;
        mcommit_rdata <= 32'b0;
    end
    else begin
        commit_valid <= instruction_commit;
        if (instruction_commit) begin
            commit_pc <= if_inst_pc;
            commit_npc <= instruction_npc;
            commit_skip_ref <= instruction_skip_ref;
        end

        mcommit_valid <= mem_access_valid;
        mcommit_wvalid <= mem_access_valid && dec_mem_we;
        mcommit_pc    <= if_inst_pc;
        mcommit_addr  <= dec_mem_we ? lsu_awaddr : lsu_araddr;
        mcommit_wdata <= lsu_wdata;
        mcommit_wstrb <= lsu_wstrb;
        mcommit_rdata <= lsu_rdata;
    end
end

always @(posedge clk or posedge rst) begin
    if (!rst) begin
        // commit_valid is delayed by one cycle.  Therefore regs_out already
        // contains the writeback result of the committed instruction here.
        if (commit_valid)
            npc_commit(
                commit_pc,
                commit_npc,
                {31'b0, commit_skip_ref},
                regs_out[0],  regs_out[1],  regs_out[2],  regs_out[3],
                regs_out[4],  regs_out[5],  regs_out[6],  regs_out[7],
                regs_out[8],  regs_out[9],  regs_out[10], regs_out[11],
                regs_out[12], regs_out[13], regs_out[14], regs_out[15],
                regs_out[16], regs_out[17], regs_out[18], regs_out[19],
                regs_out[20], regs_out[21], regs_out[22], regs_out[23],
                regs_out[24], regs_out[25], regs_out[26], regs_out[27],
                regs_out[28], regs_out[29], regs_out[30], regs_out[31]
            );

        if (ifu_rvalid && ifu_rready)
            rom_trace_fetch(ifu_araddr, ifu_rdata);

        if (instruction_fire) begin
            if (dec_ebreak)
                npc_trap(regs_out[10], if_inst_pc);
            else if (dec_illegal)
                npc_illegal_inst(if_inst_pc);
        end
    end
end

endmodule
