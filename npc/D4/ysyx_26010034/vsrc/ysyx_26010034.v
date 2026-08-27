module ysyx_26010034 (
    input         clock,
    input         reset,
    input         io_interrupt,

    input         io_master_awready,
    output        io_master_awvalid,
    output [3:0]  io_master_awid,
    output [31:0] io_master_awaddr,
    output [7:0]  io_master_awlen,
    output [2:0]  io_master_awsize,
    output [1:0]  io_master_awburst,
    output        io_master_awlock,
    output [3:0]  io_master_awcache,
    output [2:0]  io_master_awprot,
    output [3:0]  io_master_awqos,
    input         io_master_wready,
    output        io_master_wvalid,
    output [31:0] io_master_wdata,
    output [3:0]  io_master_wstrb,
    output        io_master_wlast,
    output        io_master_bready,
    input         io_master_bvalid,
    input  [3:0]  io_master_bid,
    input  [1:0]  io_master_bresp,
    input         io_master_arready,
    output        io_master_arvalid,
    output [3:0]  io_master_arid,
    output [31:0] io_master_araddr,
    output [7:0]  io_master_arlen,
    output [2:0]  io_master_arsize,
    output [1:0]  io_master_arburst,
    output        io_master_arlock,
    output [3:0]  io_master_arcache,
    output [2:0]  io_master_arprot,
    output [3:0]  io_master_arqos,
    output        io_master_rready,
    input         io_master_rvalid,
    input  [3:0]  io_master_rid,
    input  [31:0] io_master_rdata,
    input  [1:0]  io_master_rresp,
    input         io_master_rlast,

    output        io_slave_awready,
    input         io_slave_awvalid,
    input  [3:0]  io_slave_awid,
    input  [31:0] io_slave_awaddr,
    input  [7:0]  io_slave_awlen,
    input  [2:0]  io_slave_awsize,
    input  [1:0]  io_slave_awburst,
    input         io_slave_awlock,
    input  [3:0]  io_slave_awcache,
    input  [2:0]  io_slave_awprot,
    input  [3:0]  io_slave_awqos,
    output        io_slave_wready,
    input         io_slave_wvalid,
    input  [31:0] io_slave_wdata,
    input  [3:0]  io_slave_wstrb,
    input         io_slave_wlast,
    input         io_slave_bready,
    output        io_slave_bvalid,
    output [3:0]  io_slave_bid,
    output [1:0]  io_slave_bresp,
    output        io_slave_arready,
    input         io_slave_arvalid,
    input  [3:0]  io_slave_arid,
    input  [31:0] io_slave_araddr,
    input  [7:0]  io_slave_arlen,
    input  [2:0]  io_slave_arsize,
    input  [1:0]  io_slave_arburst,
    input         io_slave_arlock,
    input  [3:0]  io_slave_arcache,
    input  [2:0]  io_slave_arprot,
    input  [3:0]  io_slave_arqos,
    input         io_slave_rready,
    output        io_slave_rvalid,
    output [3:0]  io_slave_rid,
    output [31:0] io_slave_rdata,
    output [1:0]  io_slave_rresp,
    output        io_slave_rlast
);

wire [31:0] unused_pc;
wire [31:0] unused_regs [0:31];
wire [31:0] unused_return1;
wire [31:0] unused_data;
wire [31:0] unused_imm;
wire [31:0] unused_rd1;
wire        unused_we;
wire        unused_arvalid;
wire        unused_arready;
wire [31:0] unused_araddr;
wire [1:0]  unused_arsize;
wire        unused_rvalid;
wire        unused_rready;
wire [31:0] unused_rdata;
wire [1:0]  unused_rresp;
wire        unused_awvalid;
wire        unused_awready;
wire [31:0] unused_awaddr;
wire [1:0]  unused_awsize;
wire        unused_wvalid;
wire        unused_wready;
wire [31:0] unused_wdata;
wire [3:0]  unused_wstrb;
wire        unused_bvalid;
wire        unused_bready;
wire [1:0]  unused_bresp;
wire [5:0]  unused_optype;
wire [31:0] unused_inst;
wire        unused_commit_valid;
wire [31:0] unused_commit_pc;
wire        unused_mcommit_valid;
wire        unused_mcommit_wvalid;
wire [31:0] unused_mcommit_pc;
wire [31:0] unused_mcommit_addr;
wire [31:0] unused_mcommit_wdata;
wire [3:0]  unused_mcommit_wstrb;
wire [31:0] unused_mcommit_rdata;
wire [31:0] unused_csr_mstatus;
wire [31:0] unused_csr_mepc;
wire [31:0] unused_csr_mcause;
wire [31:0] unused_csr_mtvec;
wire [31:0] unused_csr_mcycle;
wire [31:0] unused_csr_mcycleh;

assign io_master_awlock  = 1'b0;
assign io_master_awcache = 4'b0;
assign io_master_awprot  = 3'b0;
assign io_master_awqos   = 4'b0;
assign io_master_arlock  = 1'b0;
assign io_master_arcache = 4'b0;
assign io_master_arprot  = 3'b0;
assign io_master_arqos   = 4'b0;

assign io_slave_awready = 1'b0;
assign io_slave_wready  = 1'b0;
assign io_slave_bvalid  = 1'b0;
assign io_slave_bid     = 4'b0;
assign io_slave_bresp   = 2'b0;
assign io_slave_arready = 1'b0;
assign io_slave_rvalid  = 1'b0;
assign io_slave_rid     = 4'b0;
assign io_slave_rdata   = 32'b0;
assign io_slave_rresp   = 2'b0;
assign io_slave_rlast   = 1'b0;

top core (
    .clk               (clock),
    .rst               (reset),
    .io_master_awready (io_master_awready),
    .io_master_awvalid (io_master_awvalid),
    .io_master_awaddr  (io_master_awaddr),
    .io_master_awid    (io_master_awid),
    .io_master_awlen   (io_master_awlen),
    .io_master_awsize  (io_master_awsize),
    .io_master_awburst (io_master_awburst),
    .io_master_wready  (io_master_wready),
    .io_master_wvalid  (io_master_wvalid),
    .io_master_wdata   (io_master_wdata),
    .io_master_wstrb   (io_master_wstrb),
    .io_master_wlast   (io_master_wlast),
    .io_master_bready  (io_master_bready),
    .io_master_bvalid  (io_master_bvalid),
    .io_master_bresp   (io_master_bresp),
    .io_master_bid     (io_master_bid),
    .io_master_arready (io_master_arready),
    .io_master_arvalid (io_master_arvalid),
    .io_master_araddr  (io_master_araddr),
    .io_master_arid    (io_master_arid),
    .io_master_arlen   (io_master_arlen),
    .io_master_arsize  (io_master_arsize),
    .io_master_arburst (io_master_arburst),
    .io_master_rready  (io_master_rready),
    .io_master_rvalid  (io_master_rvalid),
    .io_master_rresp   (io_master_rresp),
    .io_master_rdata   (io_master_rdata),
    .io_master_rlast   (io_master_rlast),
    .io_master_rid     (io_master_rid),
    .pc                (unused_pc),
    .regs_out          (unused_regs),
    .return1           (unused_return1),
    .data              (unused_data),
    .imm               (unused_imm),
    .rd1               (unused_rd1),
    .we                (unused_we),
    .arvalid           (unused_arvalid),
    .arready           (unused_arready),
    .araddr            (unused_araddr),
    .arsize            (unused_arsize),
    .rvalid            (unused_rvalid),
    .rready            (unused_rready),
    .rdata             (unused_rdata),
    .rresp             (unused_rresp),
    .awvalid           (unused_awvalid),
    .awready           (unused_awready),
    .awaddr            (unused_awaddr),
    .awsize            (unused_awsize),
    .wvalid            (unused_wvalid),
    .wready            (unused_wready),
    .wdata             (unused_wdata),
    .wstrb             (unused_wstrb),
    .bvalid            (unused_bvalid),
    .bready            (unused_bready),
    .bresp             (unused_bresp),
    .optype            (unused_optype),
    .inst              (unused_inst),
    .commit_valid      (unused_commit_valid),
    .commit_pc         (unused_commit_pc),
    .mcommit_valid     (unused_mcommit_valid),
    .mcommit_wvalid    (unused_mcommit_wvalid),
    .mcommit_pc        (unused_mcommit_pc),
    .mcommit_addr      (unused_mcommit_addr),
    .mcommit_wdata     (unused_mcommit_wdata),
    .mcommit_wstrb     (unused_mcommit_wstrb),
    .mcommit_rdata     (unused_mcommit_rdata),
    .csr_mstatus       (unused_csr_mstatus),
    .csr_mepc          (unused_csr_mepc),
    .csr_mcause        (unused_csr_mcause),
    .csr_mtvec         (unused_csr_mtvec),
    .csr_mcycle        (unused_csr_mcycle),
    .csr_mcycleh       (unused_csr_mcycleh)
);

endmodule
