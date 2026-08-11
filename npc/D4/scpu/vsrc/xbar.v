`include "cpu_defs.vh"

module xbar (
    input  wire        clk,
    input  wire        rst,

    input  wire        mst_arvalid,
    output wire        mst_arready,
    input  wire [31:0] mst_araddr,
    input  wire [1:0]  mst_arsize,
    output wire        mst_rvalid,
    input  wire        mst_rready,
    output wire [31:0] mst_rdata,
    output wire [1:0]  mst_rresp,

    input  wire        mst_awvalid,
    output wire        mst_awready,
    input  wire [31:0] mst_awaddr,
    input  wire [1:0]  mst_awsize,
    input  wire        mst_wvalid,
    output wire        mst_wready,
    input  wire [31:0] mst_wdata,
    input  wire [3:0]  mst_wstrb,
    output wire        mst_bvalid,
    input  wire        mst_bready,
    output wire [1:0]  mst_bresp,

    output wire        ram_arvalid,
    input  wire        ram_arready,
    output wire [31:0] ram_araddr,
    output wire [1:0]  ram_arsize,
    input  wire        ram_rvalid,
    output wire        ram_rready,
    input  wire [31:0] ram_rdata,
    input  wire [1:0]  ram_rresp,
    output wire        ram_awvalid,
    input  wire        ram_awready,
    output wire [31:0] ram_awaddr,
    output wire [1:0]  ram_awsize,
    output wire        ram_wvalid,
    input  wire        ram_wready,
    output wire [31:0] ram_wdata,
    output wire [3:0]  ram_wstrb,
    input  wire        ram_bvalid,
    output wire        ram_bready,
    input  wire [1:0]  ram_bresp,

    output wire        uart_arvalid,
    input  wire        uart_arready,
    output wire [31:0] uart_araddr,
    output wire [1:0]  uart_arsize,
    input  wire        uart_rvalid,
    output wire        uart_rready,
    input  wire [31:0] uart_rdata,
    input  wire [1:0]  uart_rresp,
    output wire        uart_awvalid,
    input  wire        uart_awready,
    output wire [31:0] uart_awaddr,
    output wire [1:0]  uart_awsize,
    output wire        uart_wvalid,
    input  wire        uart_wready,
    output wire [31:0] uart_wdata,
    output wire [3:0]  uart_wstrb,
    input  wire        uart_bvalid,
    output wire        uart_bready,
    input  wire [1:0]  uart_bresp,

    output wire        clint_arvalid,
    input  wire        clint_arready,
    output wire [31:0] clint_araddr,
    output wire [1:0]  clint_arsize,
    input  wire        clint_rvalid,
    output wire        clint_rready,
    input  wire [31:0] clint_rdata,
    input  wire [1:0]  clint_rresp,
    output wire        clint_awvalid,
    input  wire        clint_awready,
    output wire [31:0] clint_awaddr,
    output wire [1:0]  clint_awsize,
    output wire        clint_wvalid,
    input  wire        clint_wready,
    output wire [31:0] clint_wdata,
    output wire [3:0]  clint_wstrb,
    input  wire        clint_bvalid,
    output wire        clint_bready,
    input  wire [1:0]  clint_bresp
);

localparam SEL_RAM   = 2'd0;
localparam SEL_UART  = 2'd1;
localparam SEL_CLINT = 2'd2;
localparam SEL_ERR   = 2'd3;

localparam WR_COLLECT = 2'd0;
localparam WR_SEND    = 2'd1;
localparam WR_RESP    = 2'd2;

function [1:0] decode_addr;
    input [31:0] addr;
    begin
        if ((addr >= `RAM_BASE) && (addr < `RAM_END))
            decode_addr = SEL_RAM;
        else if ((addr & 32'hffff_fffc) == `UART_ADDR)
            decode_addr = SEL_UART;
        else if (((addr & 32'hffff_fffc) == `CLINT_MTIME_LO) ||
                 ((addr & 32'hffff_fffc) == `CLINT_MTIME_HI))
            decode_addr = SEL_CLINT;
        else
            decode_addr = SEL_ERR;
    end
endfunction

reg       read_busy;
reg [1:0] read_sel;

wire [1:0] current_read_sel;
wire       mst_ar_fire;
wire       mst_r_fire;

assign current_read_sel = decode_addr(mst_araddr);

assign ram_araddr   = mst_araddr;
assign ram_arsize   = mst_arsize;
assign uart_araddr  = mst_araddr;
assign uart_arsize  = mst_arsize;
assign clint_araddr = mst_araddr;
assign clint_arsize = mst_arsize;

assign ram_arvalid   = !read_busy && mst_arvalid && (current_read_sel == SEL_RAM);
assign uart_arvalid  = !read_busy && mst_arvalid && (current_read_sel == SEL_UART);
assign clint_arvalid = !read_busy && mst_arvalid && (current_read_sel == SEL_CLINT);

assign mst_arready = read_busy ? 1'b0 :
                     (current_read_sel == SEL_RAM)   ? ram_arready :
                     (current_read_sel == SEL_UART)  ? uart_arready :
                     (current_read_sel == SEL_CLINT) ? clint_arready : 1'b1;

assign mst_rvalid = !read_busy ? 1'b0 :
                    (read_sel == SEL_RAM)   ? ram_rvalid :
                    (read_sel == SEL_UART)  ? uart_rvalid :
                    (read_sel == SEL_CLINT) ? clint_rvalid : 1'b1;

assign mst_rdata = (read_sel == SEL_RAM)   ? ram_rdata :
                   (read_sel == SEL_UART)  ? uart_rdata :
                   (read_sel == SEL_CLINT) ? clint_rdata : 32'b0;

assign mst_rresp = (read_sel == SEL_RAM)   ? ram_rresp :
                   (read_sel == SEL_UART)  ? uart_rresp :
                   (read_sel == SEL_CLINT) ? clint_rresp : `AXI_RESP_DECERR;

assign ram_rready   = read_busy && (read_sel == SEL_RAM)   && mst_rready;
assign uart_rready  = read_busy && (read_sel == SEL_UART)  && mst_rready;
assign clint_rready = read_busy && (read_sel == SEL_CLINT) && mst_rready;

assign mst_ar_fire = mst_arvalid && mst_arready;
assign mst_r_fire  = mst_rvalid && mst_rready;

always @(posedge clk or posedge rst) begin
    if (rst) begin
        read_busy <= 1'b0;
        read_sel  <= SEL_ERR;
    end
    else begin
        if (!read_busy && mst_ar_fire) begin
            read_busy <= 1'b1;
            read_sel  <= current_read_sel;
        end
        else if (read_busy && mst_r_fire) begin
            read_busy <= 1'b0;
        end
    end
end

reg [1:0]  write_state;
reg [1:0]  write_sel;
reg        aw_buf_valid;
reg [31:0] awaddr_buf;
reg [1:0]  awsize_buf;
reg        w_buf_valid;
reg [31:0] wdata_buf;
reg [3:0]  wstrb_buf;
reg        slave_aw_pending;
reg        slave_w_pending;

wire mst_aw_fire;
wire mst_w_fire;
wire mst_b_fire;
wire selected_awready;
wire selected_wready;
wire slave_aw_fire;
wire slave_w_fire;

assign mst_awready = (write_state == WR_COLLECT) && !aw_buf_valid;
assign mst_wready  = (write_state == WR_COLLECT) && !w_buf_valid;

assign ram_awaddr   = awaddr_buf;
assign ram_awsize   = awsize_buf;
assign uart_awaddr  = awaddr_buf;
assign uart_awsize  = awsize_buf;
assign clint_awaddr = awaddr_buf;
assign clint_awsize = awsize_buf;

assign ram_wdata   = wdata_buf;
assign ram_wstrb   = wstrb_buf;
assign uart_wdata  = wdata_buf;
assign uart_wstrb  = wstrb_buf;
assign clint_wdata = wdata_buf;
assign clint_wstrb = wstrb_buf;

assign ram_awvalid   = (write_state == WR_SEND) && slave_aw_pending && (write_sel == SEL_RAM);
assign uart_awvalid  = (write_state == WR_SEND) && slave_aw_pending && (write_sel == SEL_UART);
assign clint_awvalid = (write_state == WR_SEND) && slave_aw_pending && (write_sel == SEL_CLINT);

assign ram_wvalid   = (write_state == WR_SEND) && slave_w_pending && (write_sel == SEL_RAM);
assign uart_wvalid  = (write_state == WR_SEND) && slave_w_pending && (write_sel == SEL_UART);
assign clint_wvalid = (write_state == WR_SEND) && slave_w_pending && (write_sel == SEL_CLINT);

assign selected_awready = (write_sel == SEL_RAM)   ? ram_awready :
                          (write_sel == SEL_UART)  ? uart_awready :
                          (write_sel == SEL_CLINT) ? clint_awready : 1'b1;

assign selected_wready = (write_sel == SEL_RAM)   ? ram_wready :
                         (write_sel == SEL_UART)  ? uart_wready :
                         (write_sel == SEL_CLINT) ? clint_wready : 1'b1;

assign slave_aw_fire = (write_state == WR_SEND) && slave_aw_pending && selected_awready;
assign slave_w_fire  = (write_state == WR_SEND) && slave_w_pending && selected_wready;

assign mst_bvalid = (write_state != WR_RESP) ? 1'b0 :
                    (write_sel == SEL_RAM)   ? ram_bvalid :
                    (write_sel == SEL_UART)  ? uart_bvalid :
                    (write_sel == SEL_CLINT) ? clint_bvalid : 1'b1;

assign mst_bresp = (write_sel == SEL_RAM)   ? ram_bresp :
                   (write_sel == SEL_UART)  ? uart_bresp :
                   (write_sel == SEL_CLINT) ? clint_bresp : `AXI_RESP_DECERR;

assign ram_bready   = (write_state == WR_RESP) && (write_sel == SEL_RAM)   && mst_bready;
assign uart_bready  = (write_state == WR_RESP) && (write_sel == SEL_UART)  && mst_bready;
assign clint_bready = (write_state == WR_RESP) && (write_sel == SEL_CLINT) && mst_bready;

assign mst_aw_fire = mst_awvalid && mst_awready;
assign mst_w_fire  = mst_wvalid && mst_wready;
assign mst_b_fire  = mst_bvalid && mst_bready;

always @(posedge clk or posedge rst) begin
    if (rst) begin
        write_state      <= WR_COLLECT;
        write_sel        <= SEL_ERR;
        aw_buf_valid     <= 1'b0;
        awaddr_buf       <= 32'b0;
        awsize_buf       <= 2'b0;
        w_buf_valid      <= 1'b0;
        wdata_buf        <= 32'b0;
        wstrb_buf        <= 4'b0;
        slave_aw_pending <= 1'b0;
        slave_w_pending  <= 1'b0;
    end
    else begin
        case (write_state)
            WR_COLLECT: begin
                if (mst_aw_fire) begin
                    aw_buf_valid <= 1'b1;
                    awaddr_buf   <= mst_awaddr;
                    awsize_buf   <= mst_awsize;
                    write_sel    <= decode_addr(mst_awaddr);
                end

                if (mst_w_fire) begin
                    w_buf_valid <= 1'b1;
                    wdata_buf   <= mst_wdata;
                    wstrb_buf   <= mst_wstrb;
                end

                if ((aw_buf_valid || mst_aw_fire) &&
                    (w_buf_valid || mst_w_fire)) begin
                    write_state      <= WR_SEND;
                    slave_aw_pending <= 1'b1;
                    slave_w_pending  <= 1'b1;
                end
            end

            WR_SEND: begin
                if (slave_aw_fire)
                    slave_aw_pending <= 1'b0;

                if (slave_w_fire)
                    slave_w_pending <= 1'b0;

                if ((!slave_aw_pending || slave_aw_fire) &&
                    (!slave_w_pending || slave_w_fire)) begin
                    write_state <= WR_RESP;
                end
            end

            WR_RESP: begin
                if (mst_b_fire) begin
                    write_state      <= WR_COLLECT;
                    aw_buf_valid     <= 1'b0;
                    w_buf_valid      <= 1'b0;
                    slave_aw_pending <= 1'b0;
                    slave_w_pending  <= 1'b0;
                end
            end

            default: begin
                write_state <= WR_COLLECT;
            end
        endcase
    end
end

endmodule
