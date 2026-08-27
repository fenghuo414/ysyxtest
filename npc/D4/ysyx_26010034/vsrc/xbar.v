`include "cpu_defs.vh"

// One-outstanding AXI4 crossbar. The master side supports bursts and IDs;
// each downstream device keeps the existing single-beat AXI4-Lite-like port.
module xbar (
    input  wire        clk,
    input  wire        rst,

    input  wire        mst_arvalid,
    output wire        mst_arready,
    input  wire [31:0] mst_araddr,
    input  wire [3:0]  mst_arid,
    input  wire [7:0]  mst_arlen,
    input  wire [2:0]  mst_arsize,
    input  wire [1:0]  mst_arburst,
    output wire        mst_rvalid,
    input  wire        mst_rready,
    output wire [31:0] mst_rdata,
    output wire [1:0]  mst_rresp,
    output wire        mst_rlast,
    output wire [3:0]  mst_rid,

    input  wire        mst_awvalid,
    output wire        mst_awready,
    input  wire [31:0] mst_awaddr,
    input  wire [3:0]  mst_awid,
    input  wire [7:0]  mst_awlen,
    input  wire [2:0]  mst_awsize,
    input  wire [1:0]  mst_awburst,
    input  wire        mst_wvalid,
    output wire        mst_wready,
    input  wire [31:0] mst_wdata,
    input  wire [3:0]  mst_wstrb,
    input  wire        mst_wlast,
    output wire        mst_bvalid,
    input  wire        mst_bready,
    output wire [1:0]  mst_bresp,
    output wire [3:0]  mst_bid,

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

localparam [1:0] SEL_RAM   = 2'd0;
localparam [1:0] SEL_UART  = 2'd1;
localparam [1:0] SEL_CLINT = 2'd2;
localparam [1:0] SEL_ERR   = 2'd3;

localparam [1:0] AXI_BURST_FIXED = 2'b00;
localparam [1:0] AXI_BURST_INCR  = 2'b01;
localparam [1:0] AXI_BURST_WRAP  = 2'b10;

localparam [1:0] RD_IDLE   = 2'd0;
localparam [1:0] RD_ISSUE  = 2'd1;
localparam [1:0] RD_RETURN = 2'd2;

localparam [1:0] WR_COLLECT = 2'd0;
localparam [1:0] WR_SEND    = 2'd1;
localparam [1:0] WR_WAIT_B  = 2'd2;
localparam [1:0] WR_RESP    = 2'd3;

function [1:0] decode_transfer;
    input [31:0] addr;
    input [2:0]  size;
    reg   [31:0] step;
    reg   [31:0] aligned_addr;
    reg   [32:0] last_addr;
    begin
        step         = 32'd1 << size;
        aligned_addr = addr & ~(step - 32'd1);
        last_addr    = {1'b0, aligned_addr} + {1'b0, step} - 33'd1;
        if (size > 3'd2)
            decode_transfer = SEL_ERR;
        else if ((addr >= `RAM_BASE) &&
                 (last_addr < {1'b0, `RAM_END}))
            decode_transfer = SEL_RAM;
        else if ((addr >= `UART_ADDR) &&
                 (last_addr <= {1'b0, `UART_ADDR} + 33'd3))
            decode_transfer = SEL_UART;
        else if (((addr >= `CLINT_MTIME_LO) &&
                  (last_addr <= {1'b0, `CLINT_MTIME_LO} + 33'd3)) ||
                 ((addr >= `CLINT_MTIME_HI) &&
                  (last_addr <= {1'b0, `CLINT_MTIME_HI} + 33'd3)))
            decode_transfer = SEL_CLINT;
        else
            decode_transfer = SEL_ERR;
    end
endfunction


function burst_legal;
    input [31:0] addr;
    input [7:0]  len;
    input [2:0]  size;
    input [1:0]  burst;
    reg   [32:0] step;
    reg   [32:0] total_bytes;
    reg   [32:0] last_byte;
    reg   [31:0] wrap_bytes;
    reg   [31:0] wrap_base;
    begin
        step        = 33'd1 << size;
        total_bytes = ({25'd0, len} + 33'd1) << size;
        last_byte   = {1'b0, (addr & ~(step[31:0] - 32'd1))} +
                      step - 33'd1;
        wrap_bytes  = total_bytes[31:0];
        wrap_base   = addr & ~(wrap_bytes - 32'd1);
        burst_legal = 1'b1;

        if (size > 3'd2)
            burst_legal = 1'b0;
        else begin
            case (burst)
                AXI_BURST_FIXED: begin
                    if ((len > 8'd15) || last_byte[32] ||
                        (last_byte[31:12] != addr[31:12]))
                        burst_legal = 1'b0;
                end

                AXI_BURST_INCR: begin
                    last_byte = {1'b0,
                                 (addr & ~(step[31:0] - 32'd1))} +
                                total_bytes - 33'd1;
                    if (last_byte[32] ||
                        (last_byte[31:12] != addr[31:12]))
                        burst_legal = 1'b0;
                end

                AXI_BURST_WRAP: begin
                    if (!((len == 8'd1) || (len == 8'd3) ||
                          (len == 8'd7) || (len == 8'd15)) ||
                        ((addr & (step[31:0] - 32'd1)) != 32'd0))
                        burst_legal = 1'b0;
                    last_byte = {1'b0, wrap_base} + total_bytes - 33'd1;
                    if (last_byte[32] ||
                        (last_byte[31:12] != wrap_base[31:12]))
                        burst_legal = 1'b0;
                end

                default: burst_legal = 1'b0;
            endcase
        end
    end
endfunction

function [31:0] next_burst_addr;
    input [31:0] addr;
    input [31:0] start_addr;
    input [7:0]  len;
    input [2:0]  size;
    input [1:0]  burst;
    reg   [31:0] step;
    reg   [31:0] wrap_bytes;
    reg   [31:0] wrap_base;
    reg   [32:0] candidate;
    begin
        step       = 32'd1 << size;
        wrap_bytes = ({24'd0, len} + 32'd1) << size;
        wrap_base  = start_addr & ~(wrap_bytes - 32'd1);
        candidate  = {1'b0, addr} + {1'b0, step};

        case (burst)
            AXI_BURST_FIXED: next_burst_addr = addr;
            AXI_BURST_INCR:
                next_burst_addr = (addr & ~(step - 32'd1)) + step;
            AXI_BURST_WRAP: begin
                if (candidate >= ({1'b0, wrap_base} + {1'b0, wrap_bytes}))
                    next_burst_addr = wrap_base;
                else
                    next_burst_addr = candidate[31:0];
            end
            default: next_burst_addr = addr;
        endcase
    end
endfunction


function [1:0] merge_resp;
    input [1:0] old_resp;
    input [1:0] new_resp;
    begin
        if ((old_resp == `AXI_RESP_DECERR) ||
            (new_resp == `AXI_RESP_DECERR))
            merge_resp = `AXI_RESP_DECERR;
        else if ((old_resp == `AXI_RESP_SLVERR) ||
                 (new_resp == `AXI_RESP_SLVERR))
            merge_resp = `AXI_RESP_SLVERR;
        else if (old_resp != `AXI_RESP_OKAY)
            merge_resp = old_resp;
        else
            merge_resp = new_resp;
    end
endfunction


reg [1:0]  read_state;
reg [31:0] read_start_addr_reg;
reg [31:0] read_addr_reg;
reg [3:0]  read_id_reg;
reg [7:0]  read_len_reg;
reg [7:0]  read_beat_reg;
reg [2:0]  read_size_reg;
reg [1:0]  read_burst_reg;
reg [1:0]  read_target_sel_reg;
reg        read_force_error_reg;

wire [1:0]  read_decoded_sel;
wire [1:0]  read_beat_sel;
wire        selected_arready;
wire        selected_rvalid;
wire [31:0] selected_rdata_raw;
wire [31:0] selected_rdata;
wire [1:0]  selected_rresp;
wire        mst_ar_fire;
wire        slave_ar_fire;
wire        mst_r_fire;
wire        read_last_beat;

assign read_decoded_sel = decode_transfer(read_addr_reg, read_size_reg);
assign read_beat_sel = (read_force_error_reg ||
                        (read_decoded_sel != read_target_sel_reg))
                       ? SEL_ERR : read_target_sel_reg;

assign mst_arready = (read_state == RD_IDLE);
assign mst_ar_fire = mst_arvalid && mst_arready;

assign ram_araddr   = read_addr_reg;
assign ram_arsize   = read_size_reg[1:0];
assign uart_araddr  = read_addr_reg;
assign uart_arsize  = read_size_reg[1:0];
assign clint_araddr = read_addr_reg;
assign clint_arsize = read_size_reg[1:0];

assign ram_arvalid   = (read_state == RD_ISSUE) && (read_beat_sel == SEL_RAM);
assign uart_arvalid  = (read_state == RD_ISSUE) && (read_beat_sel == SEL_UART);
assign clint_arvalid = (read_state == RD_ISSUE) && (read_beat_sel == SEL_CLINT);

assign selected_arready = (read_beat_sel == SEL_RAM)   ? ram_arready :
                          (read_beat_sel == SEL_UART)  ? uart_arready :
                          (read_beat_sel == SEL_CLINT) ? clint_arready : 1'b1;
assign slave_ar_fire = (read_state == RD_ISSUE) && selected_arready;

assign selected_rvalid = (read_beat_sel == SEL_RAM)   ? ram_rvalid :
                         (read_beat_sel == SEL_UART)  ? uart_rvalid :
                         (read_beat_sel == SEL_CLINT) ? clint_rvalid : 1'b1;
assign selected_rdata_raw = (read_beat_sel == SEL_RAM)   ? ram_rdata :
                            (read_beat_sel == SEL_UART)  ? uart_rdata :
                            (read_beat_sel == SEL_CLINT) ? clint_rdata : 32'b0;

assign selected_rdata = selected_rdata_raw << {read_addr_reg[1:0], 3'b000};
assign selected_rresp = (read_beat_sel == SEL_RAM)   ? ram_rresp :
                        (read_beat_sel == SEL_UART)  ? uart_rresp :
                        (read_beat_sel == SEL_CLINT) ? clint_rresp :
                                                       `AXI_RESP_DECERR;

assign read_last_beat = (read_beat_reg == read_len_reg);
assign mst_rvalid = (read_state == RD_RETURN) && selected_rvalid;
assign mst_rdata  = selected_rdata;
assign mst_rresp  = selected_rresp;
assign mst_rlast  = (read_state == RD_RETURN) && read_last_beat;
assign mst_rid    = read_id_reg;
assign mst_r_fire = mst_rvalid && mst_rready;

assign ram_rready   = (read_state == RD_RETURN) &&
                      (read_beat_sel == SEL_RAM) && mst_rready;
assign uart_rready  = (read_state == RD_RETURN) &&
                      (read_beat_sel == SEL_UART) && mst_rready;
assign clint_rready = (read_state == RD_RETURN) &&
                      (read_beat_sel == SEL_CLINT) && mst_rready;

always @(posedge clk or posedge rst) begin
    if (rst) begin
        read_state           <= RD_IDLE;
        read_start_addr_reg  <= 32'b0;
        read_addr_reg        <= 32'b0;
        read_id_reg          <= 4'b0;
        read_len_reg         <= 8'b0;
        read_beat_reg        <= 8'b0;
        read_size_reg        <= 3'b0;
        read_burst_reg       <= AXI_BURST_INCR;
        read_target_sel_reg  <= SEL_ERR;
        read_force_error_reg <= 1'b0;
    end
    else begin
        case (read_state)
            RD_IDLE: begin
                if (mst_ar_fire) begin
                    read_start_addr_reg <= mst_araddr;
                    read_addr_reg       <= mst_araddr;
                    read_id_reg         <= mst_arid;
                    read_len_reg        <= mst_arlen;
                    read_beat_reg       <= 8'b0;
                    read_size_reg       <= mst_arsize;
                    read_burst_reg      <= mst_arburst;
                    read_target_sel_reg <= decode_transfer(mst_araddr,
                                                           mst_arsize);
                    read_force_error_reg <=
                        !burst_legal(mst_araddr, mst_arlen, mst_arsize,
                                     mst_arburst) ||
                        (decode_transfer(mst_araddr, mst_arsize) == SEL_ERR) ||
                        ((decode_transfer(mst_araddr, mst_arsize) != SEL_RAM) &&
                         (mst_arlen != 8'd0));
                    read_state <= RD_ISSUE;
                end
            end

            RD_ISSUE: begin
                if (slave_ar_fire)
                    read_state <= RD_RETURN;
            end

            RD_RETURN: begin
                if (mst_r_fire) begin
                    if (read_last_beat) begin
                        read_state <= RD_IDLE;
                    end
                    else begin
                        read_addr_reg <= next_burst_addr(
                            read_addr_reg, read_start_addr_reg, read_len_reg,
                            read_size_reg, read_burst_reg);
                        read_beat_reg <= read_beat_reg + 8'd1;
                        read_state    <= RD_ISSUE;
                    end
                end
            end

            default: read_state <= RD_IDLE;
        endcase
    end
end

reg [1:0]  write_state;
reg        aw_buf_valid;
reg [31:0] write_start_addr_reg;
reg [31:0] write_addr_reg;
reg [3:0]  write_id_reg;
reg [7:0]  write_len_reg;
reg [7:0]  write_beat_reg;
reg [2:0]  write_size_reg;
reg [1:0]  write_burst_reg;
reg [1:0]  write_target_sel_reg;
reg        write_force_error_reg;
reg        w_buf_valid;
reg [31:0] wdata_buf;
reg [3:0]  wstrb_buf;
reg        wlast_buf;
reg        slave_aw_pending;
reg        slave_w_pending;
reg [1:0]  write_resp_reg;

wire [1:0] write_decoded_sel;
wire [1:0] write_beat_sel;
wire       mst_aw_fire;
wire       mst_w_fire;
wire       mst_b_fire;
wire       selected_awready;
wire       selected_wready;
wire       selected_bvalid;
wire [1:0] selected_bresp;
wire       slave_aw_fire;
wire       slave_w_fire;
wire       slave_b_fire;
wire       write_last_beat;
wire       write_wlast_error;
wire [1:0] write_beat_resp;
wire [4:0] write_lane_shift;

assign write_decoded_sel = decode_transfer(write_addr_reg, write_size_reg);
assign write_beat_sel = (write_force_error_reg ||
                         (write_decoded_sel != write_target_sel_reg))
                        ? SEL_ERR : write_target_sel_reg;

assign mst_awready = (write_state == WR_COLLECT) && !aw_buf_valid;
assign mst_wready  = (write_state == WR_COLLECT) && !w_buf_valid;
assign mst_aw_fire = mst_awvalid && mst_awready;
assign mst_w_fire  = mst_wvalid && mst_wready;

assign ram_awaddr   = write_addr_reg;
assign ram_awsize   = write_size_reg[1:0];
assign uart_awaddr  = write_addr_reg;
assign uart_awsize  = write_size_reg[1:0];
assign clint_awaddr = write_addr_reg;
assign clint_awsize = write_size_reg[1:0];

assign write_lane_shift = {write_addr_reg[1:0], 3'b000};
assign ram_wdata    = wdata_buf >> write_lane_shift;
assign ram_wstrb    = wstrb_buf >> write_addr_reg[1:0];
assign uart_wdata   = wdata_buf >> write_lane_shift;
assign uart_wstrb   = wstrb_buf >> write_addr_reg[1:0];
assign clint_wdata  = wdata_buf >> write_lane_shift;
assign clint_wstrb  = wstrb_buf >> write_addr_reg[1:0];

assign ram_awvalid   = (write_state == WR_SEND) && slave_aw_pending &&
                       (write_beat_sel == SEL_RAM);
assign uart_awvalid  = (write_state == WR_SEND) && slave_aw_pending &&
                       (write_beat_sel == SEL_UART);
assign clint_awvalid = (write_state == WR_SEND) && slave_aw_pending &&
                       (write_beat_sel == SEL_CLINT);

assign ram_wvalid   = (write_state == WR_SEND) && slave_w_pending &&
                      (write_beat_sel == SEL_RAM);
assign uart_wvalid  = (write_state == WR_SEND) && slave_w_pending &&
                      (write_beat_sel == SEL_UART);
assign clint_wvalid = (write_state == WR_SEND) && slave_w_pending &&
                      (write_beat_sel == SEL_CLINT);

assign selected_awready = (write_beat_sel == SEL_RAM)   ? ram_awready :
                          (write_beat_sel == SEL_UART)  ? uart_awready :
                          (write_beat_sel == SEL_CLINT) ? clint_awready : 1'b1;
assign selected_wready = (write_beat_sel == SEL_RAM)   ? ram_wready :
                         (write_beat_sel == SEL_UART)  ? uart_wready :
                         (write_beat_sel == SEL_CLINT) ? clint_wready : 1'b1;

assign slave_aw_fire = (write_state == WR_SEND) && slave_aw_pending &&
                       selected_awready;
assign slave_w_fire  = (write_state == WR_SEND) && slave_w_pending &&
                       selected_wready;

assign selected_bvalid = (write_beat_sel == SEL_RAM)   ? ram_bvalid :
                         (write_beat_sel == SEL_UART)  ? uart_bvalid :
                         (write_beat_sel == SEL_CLINT) ? clint_bvalid : 1'b1;
assign selected_bresp = (write_beat_sel == SEL_RAM)   ? ram_bresp :
                        (write_beat_sel == SEL_UART)  ? uart_bresp :
                        (write_beat_sel == SEL_CLINT) ? clint_bresp :
                                                        `AXI_RESP_DECERR;
assign slave_b_fire = (write_state == WR_WAIT_B) && selected_bvalid;

assign ram_bready   = (write_state == WR_WAIT_B) &&
                      (write_beat_sel == SEL_RAM);
assign uart_bready  = (write_state == WR_WAIT_B) &&
                      (write_beat_sel == SEL_UART);
assign clint_bready = (write_state == WR_WAIT_B) &&
                      (write_beat_sel == SEL_CLINT);

assign write_last_beat   = (write_beat_reg == write_len_reg);
assign write_wlast_error = (wlast_buf != write_last_beat);
assign write_beat_resp   = merge_resp(
    selected_bresp,
    write_wlast_error ? `AXI_RESP_SLVERR : `AXI_RESP_OKAY);

assign mst_bvalid = (write_state == WR_RESP);
assign mst_bresp  = write_resp_reg;
assign mst_bid    = write_id_reg;
assign mst_b_fire = mst_bvalid && mst_bready;

always @(posedge clk or posedge rst) begin
    if (rst) begin
        write_state           <= WR_COLLECT;
        aw_buf_valid          <= 1'b0;
        write_start_addr_reg  <= 32'b0;
        write_addr_reg        <= 32'b0;
        write_id_reg          <= 4'b0;
        write_len_reg         <= 8'b0;
        write_beat_reg        <= 8'b0;
        write_size_reg        <= 3'b0;
        write_burst_reg       <= AXI_BURST_INCR;
        write_target_sel_reg  <= SEL_ERR;
        write_force_error_reg <= 1'b0;
        w_buf_valid           <= 1'b0;
        wdata_buf             <= 32'b0;
        wstrb_buf             <= 4'b0;
        wlast_buf             <= 1'b0;
        slave_aw_pending      <= 1'b0;
        slave_w_pending       <= 1'b0;
        write_resp_reg        <= `AXI_RESP_OKAY;
    end
    else begin
        case (write_state)
            WR_COLLECT: begin
                if (mst_aw_fire) begin
                    aw_buf_valid         <= 1'b1;
                    write_start_addr_reg <= mst_awaddr;
                    write_addr_reg       <= mst_awaddr;
                    write_id_reg         <= mst_awid;
                    write_len_reg        <= mst_awlen;
                    write_beat_reg       <= 8'b0;
                    write_size_reg       <= mst_awsize;
                    write_burst_reg      <= mst_awburst;
                    write_target_sel_reg <= decode_transfer(mst_awaddr,
                                                            mst_awsize);
                    write_force_error_reg <=
                        !burst_legal(mst_awaddr, mst_awlen, mst_awsize,
                                     mst_awburst) ||
                        (decode_transfer(mst_awaddr, mst_awsize) == SEL_ERR) ||
                        ((decode_transfer(mst_awaddr, mst_awsize) != SEL_RAM) &&
                         (mst_awlen != 8'd0));
                    write_resp_reg <= `AXI_RESP_OKAY;
                end

                if (mst_w_fire) begin
                    w_buf_valid <= 1'b1;
                    wdata_buf   <= mst_wdata;
                    wstrb_buf   <= mst_wstrb;
                    wlast_buf   <= mst_wlast;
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
                    (!slave_w_pending || slave_w_fire))
                    write_state <= WR_WAIT_B;
            end

            WR_WAIT_B: begin
                if (slave_b_fire) begin
                    write_resp_reg <= merge_resp(write_resp_reg,
                                                 write_beat_resp);
                    if (write_last_beat) begin
                        write_state <= WR_RESP;
                    end
                    else begin
                        write_addr_reg <= next_burst_addr(
                            write_addr_reg, write_start_addr_reg,
                            write_len_reg, write_size_reg, write_burst_reg);
                        write_beat_reg    <= write_beat_reg + 8'd1;
                        w_buf_valid       <= 1'b0;
                        slave_aw_pending  <= 1'b0;
                        slave_w_pending   <= 1'b0;
                        write_state       <= WR_COLLECT;
                    end
                end
            end

            WR_RESP: begin
                if (mst_b_fire) begin
                    write_state           <= WR_COLLECT;
                    aw_buf_valid          <= 1'b0;
                    w_buf_valid           <= 1'b0;
                    slave_aw_pending      <= 1'b0;
                    slave_w_pending       <= 1'b0;
                    write_force_error_reg <= 1'b0;
                end
            end

            default: write_state <= WR_COLLECT;
        endcase
    end
end

endmodule
