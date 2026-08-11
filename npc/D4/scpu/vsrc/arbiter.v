`include "cpu_defs.vh"

module arbiter (
    input  wire        clk,
    input  wire        rst,

    input  wire        ifu_arvalid,
    output wire        ifu_arready,
    input  wire [31:0] ifu_araddr,
    output wire        ifu_rvalid,
    input  wire        ifu_rready,
    output wire [31:0] ifu_rdata,
    output wire [1:0]  ifu_rresp,

    input  wire        lsu_arvalid,
    output wire        lsu_arready,
    input  wire [31:0] lsu_araddr,
    input  wire [1:0]  lsu_arsize,
    output wire        lsu_rvalid,
    input  wire        lsu_rready,
    output wire [31:0] lsu_rdata,
    output wire [1:0]  lsu_rresp,

    input  wire        lsu_awvalid,
    output wire        lsu_awready,
    input  wire [31:0] lsu_awaddr,
    input  wire [1:0]  lsu_awsize,
    input  wire        lsu_wvalid,
    output wire        lsu_wready,
    input  wire [31:0] lsu_wdata,
    input  wire [3:0]  lsu_wstrb,
    output wire        lsu_bvalid,
    input  wire        lsu_bready,
    output wire [1:0]  lsu_bresp,

    output wire        mem_arvalid,
    input  wire        mem_arready,
    output wire [31:0] mem_araddr,
    output wire [1:0]  mem_arsize,
    input  wire        mem_rvalid,
    output wire        mem_rready,
    input  wire [31:0] mem_rdata,
    input  wire [1:0]  mem_rresp,

    output wire        mem_awvalid,
    input  wire        mem_awready,
    output wire [31:0] mem_awaddr,
    output wire [1:0]  mem_awsize,
    output wire        mem_wvalid,
    input  wire        mem_wready,
    output wire [31:0] mem_wdata,
    output wire [3:0]  mem_wstrb,
    input  wire        mem_bvalid,
    output wire        mem_bready,
    input  wire [1:0]  mem_bresp
);

localparam ARB_IDLE       = 2'd0;
localparam ARB_WAIT_IFU_R = 2'd1;
localparam ARB_WAIT_LSU_R = 2'd2;

reg [1:0]  state;

wire grant_lsu;
wire grant_ifu;
wire mem_ar_fire;
wire mem_r_fire;

assign grant_lsu = (state == ARB_IDLE) && lsu_arvalid;
assign grant_ifu = (state == ARB_IDLE) && !lsu_arvalid && ifu_arvalid;

assign mem_arvalid = grant_lsu || grant_ifu;
assign mem_araddr  = grant_lsu ? lsu_araddr : ifu_araddr;
assign mem_arsize  = grant_lsu ? lsu_arsize : `MEM_WORD;

assign lsu_arready = grant_lsu && mem_arready;
assign ifu_arready = grant_ifu && mem_arready;

assign lsu_rvalid = (state == ARB_WAIT_LSU_R) && mem_rvalid;
assign ifu_rvalid = (state == ARB_WAIT_IFU_R) && mem_rvalid;
assign lsu_rdata  = mem_rdata;
assign ifu_rdata  = mem_rdata;
assign lsu_rresp  = mem_rresp;
assign ifu_rresp  = mem_rresp;

assign mem_rready = (state == ARB_WAIT_LSU_R) ? lsu_rready :
                    (state == ARB_WAIT_IFU_R) ? ifu_rready : 1'b0;

assign mem_ar_fire = mem_arvalid && mem_arready;
assign mem_r_fire  = mem_rvalid && mem_rready;

// Only the LSU writes, so the write channels do not need arbitration.
assign mem_awvalid = lsu_awvalid;
assign lsu_awready = mem_awready;
assign mem_awaddr  = lsu_awaddr;
assign mem_awsize  = lsu_awsize;

assign mem_wvalid = lsu_wvalid;
assign lsu_wready = mem_wready;
assign mem_wdata  = lsu_wdata;
assign mem_wstrb  = lsu_wstrb;

assign lsu_bvalid = mem_bvalid;
assign mem_bready = lsu_bready;
assign lsu_bresp  = mem_bresp;

always @(posedge clk or posedge rst) begin
    if (rst) begin
        state <= ARB_IDLE;
    end
    else begin
        case (state)
            ARB_IDLE: begin
                if (mem_ar_fire) begin
                    if (grant_lsu) begin
                        state <= ARB_WAIT_LSU_R;
                    end
                    else begin
                        state <= ARB_WAIT_IFU_R;
                    end
                end
            end

            ARB_WAIT_IFU_R: begin
                if (mem_r_fire)
                    state <= ARB_IDLE;
            end

            ARB_WAIT_LSU_R: begin
                if (mem_r_fire)
                    state <= ARB_IDLE;
            end

            default: begin
                state <= ARB_IDLE;
            end
        endcase
    end
end

endmodule
