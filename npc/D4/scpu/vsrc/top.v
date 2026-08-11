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

wire instruction_fire;
wire instruction_commit;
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

wire        ram_arvalid;
wire        ram_arready;
wire [31:0] ram_araddr;
wire [1:0]  ram_arsize;
wire        ram_rvalid;
wire        ram_rready;
wire [31:0] ram_rdata;
wire [1:0]  ram_rresp;
wire        ram_awvalid;
wire        ram_awready;
wire [31:0] ram_awaddr;
wire [1:0]  ram_awsize;
wire        ram_wvalid;
wire        ram_wready;
wire [31:0] ram_wdata;
wire [3:0]  ram_wstrb;
wire        ram_bvalid;
wire        ram_bready;
wire [1:0]  ram_bresp;

wire        uart_arvalid;
wire        uart_arready;
wire [31:0] uart_araddr;
wire [1:0]  uart_arsize;
wire        uart_rvalid;
wire        uart_rready;
wire [31:0] uart_rdata;
wire [1:0]  uart_rresp;
wire        uart_awvalid;
wire        uart_awready;
wire [31:0] uart_awaddr;
wire [1:0]  uart_awsize;
wire        uart_wvalid;
wire        uart_wready;
wire [31:0] uart_wdata;
wire [3:0]  uart_wstrb;
wire        uart_bvalid;
wire        uart_bready;
wire [1:0]  uart_bresp;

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
    .trap_pc    (trap_pc),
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

xbar xbar0 (
    .clk           (clk),
    .rst           (rst),

    .mst_arvalid   (mem_arvalid),
    .mst_arready   (mem_arready),
    .mst_araddr    (mem_araddr),
    .mst_arsize    (mem_arsize),
    .mst_rvalid    (mem_rvalid),
    .mst_rready    (mem_rready),
    .mst_rdata     (mem_rdata),
    .mst_rresp     (mem_rresp),
    .mst_awvalid   (mem_awvalid),
    .mst_awready   (mem_awready),
    .mst_awaddr    (mem_awaddr),
    .mst_awsize    (mem_awsize),
    .mst_wvalid    (mem_wvalid),
    .mst_wready    (mem_wready),
    .mst_wdata     (mem_wdata),
    .mst_wstrb     (mem_wstrb),
    .mst_bvalid    (mem_bvalid),
    .mst_bready    (mem_bready),
    .mst_bresp     (mem_bresp),

    .ram_arvalid   (ram_arvalid),
    .ram_arready   (ram_arready),
    .ram_araddr    (ram_araddr),
    .ram_arsize    (ram_arsize),
    .ram_rvalid    (ram_rvalid),
    .ram_rready    (ram_rready),
    .ram_rdata     (ram_rdata),
    .ram_rresp     (ram_rresp),
    .ram_awvalid   (ram_awvalid),
    .ram_awready   (ram_awready),
    .ram_awaddr    (ram_awaddr),
    .ram_awsize    (ram_awsize),
    .ram_wvalid    (ram_wvalid),
    .ram_wready    (ram_wready),
    .ram_wdata     (ram_wdata),
    .ram_wstrb     (ram_wstrb),
    .ram_bvalid    (ram_bvalid),
    .ram_bready    (ram_bready),
    .ram_bresp     (ram_bresp),

    .uart_arvalid  (uart_arvalid),
    .uart_arready  (uart_arready),
    .uart_araddr   (uart_araddr),
    .uart_arsize   (uart_arsize),
    .uart_rvalid   (uart_rvalid),
    .uart_rready   (uart_rready),
    .uart_rdata    (uart_rdata),
    .uart_rresp    (uart_rresp),
    .uart_awvalid  (uart_awvalid),
    .uart_awready  (uart_awready),
    .uart_awaddr   (uart_awaddr),
    .uart_awsize   (uart_awsize),
    .uart_wvalid   (uart_wvalid),
    .uart_wready   (uart_wready),
    .uart_wdata    (uart_wdata),
    .uart_wstrb    (uart_wstrb),
    .uart_bvalid   (uart_bvalid),
    .uart_bready   (uart_bready),
    .uart_bresp    (uart_bresp),

    .clint_arvalid (clint_arvalid),
    .clint_arready (clint_arready),
    .clint_araddr  (clint_araddr),
    .clint_arsize  (clint_arsize),
    .clint_rvalid  (clint_rvalid),
    .clint_rready  (clint_rready),
    .clint_rdata   (clint_rdata),
    .clint_rresp   (clint_rresp),
    .clint_awvalid (clint_awvalid),
    .clint_awready (clint_awready),
    .clint_awaddr  (clint_awaddr),
    .clint_awsize  (clint_awsize),
    .clint_wvalid  (clint_wvalid),
    .clint_wready  (clint_wready),
    .clint_wdata   (clint_wdata),
    .clint_wstrb   (clint_wstrb),
    .clint_bvalid  (clint_bvalid),
    .clint_bready  (clint_bready),
    .clint_bresp   (clint_bresp)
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
    .arvalid (ram_arvalid),
    .arready (ram_arready),
    .araddr  (ram_araddr),
    .arsize  (ram_arsize),
    .rvalid  (ram_rvalid),
    .rready  (ram_rready),
    .rdata   (ram_rdata),
    .rresp   (ram_rresp),
    .awvalid (ram_awvalid),
    .awready (ram_awready),
    .awaddr  (ram_awaddr),
    .awsize  (ram_awsize),
    .wvalid  (ram_wvalid),
    .wready  (ram_wready),
    .wdata   (ram_wdata),
    .wstrb   (ram_wstrb),
    .bvalid  (ram_bvalid),
    .bready  (ram_bready),
    .bresp   (ram_bresp)
);

uart uart0 (
    .clk     (clk),
    .rst     (rst),
    .arvalid (uart_arvalid),
    .arready (uart_arready),
    .araddr  (uart_araddr),
    .arsize  (uart_arsize),
    .rvalid  (uart_rvalid),
    .rready  (uart_rready),
    .rdata   (uart_rdata),
    .rresp   (uart_rresp),
    .awvalid (uart_awvalid),
    .awready (uart_awready),
    .awaddr  (uart_awaddr),
    .awsize  (uart_awsize),
    .wvalid  (uart_wvalid),
    .wready  (uart_wready),
    .wdata   (uart_wdata),
    .wstrb   (uart_wstrb),
    .bvalid  (uart_bvalid),
    .bready  (uart_bready),
    .bresp   (uart_bresp)
);

clint clint0 (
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
        commit_valid  <= 1'b0;
        commit_pc     <= 32'b0;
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
        if (instruction_commit)
            commit_pc <= if_inst_pc;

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
