`include "cpu_defs.vh"

module LSU (
    input  wire        clk,
    input  wire        rst,

    input  wire        rreq_valid,
    input  wire        wreq_valid,
    input  wire [1:0]  size,
    input  wire        load_unsigned,
    input  wire [31:0] effective_addr,
    input  wire [31:0] store_data,
    output wire        op_done,

    output wire        arvalid,
    input  wire        arready,
    output reg  [31:0] araddr,
    output reg  [1:0]  arsize,

    input  wire        rvalid,
    output wire        rready,
    input  wire [31:0] rdata,
    input  wire [1:0]  rresp,

    output wire        awvalid,
    input  wire        awready,
    output reg  [31:0] awaddr,
    output reg  [1:0]  awsize,

    output wire        wvalid,
    input  wire        wready,
    output reg  [31:0] wdata,
    output reg  [3:0]  wstrb,

    input  wire        bvalid,
    output wire        bready,
    input  wire [1:0]  bresp,

    output reg  [31:0] load_data
);

localparam LSU_IDLE       = 2'd0;
localparam LSU_READ_RESP  = 2'd1;
localparam LSU_WRITE_REQ  = 2'd2;
localparam LSU_WRITE_RESP = 2'd3;

reg [1:0] state;
reg [1:0] saved_size;
reg       saved_unsigned;
reg [31:0] saved_addr;
reg [31:0] saved_wdata;
reg [3:0]  saved_wstrb;
reg        aw_pending;
reg        w_pending;

wire ar_fire;
wire r_fire;
wire aw_fire;
wire w_fire;
wire b_fire;
wire [31:0] lane_aligned_rdata;

assign arvalid = (state == LSU_IDLE) && rreq_valid;
assign rready  = (state == LSU_READ_RESP) && rreq_valid;
assign awvalid = ((state == LSU_IDLE) && wreq_valid) || ((state == LSU_WRITE_REQ) && aw_pending);
assign wvalid  = ((state == LSU_IDLE) && wreq_valid) || ((state == LSU_WRITE_REQ) && w_pending);
assign bready  = (state == LSU_WRITE_RESP) && wreq_valid;

assign ar_fire = arvalid && arready;
assign r_fire  = rvalid && rready;
assign aw_fire = awvalid && awready;
assign w_fire  = wvalid && wready;
assign b_fire  = bvalid && bready;
assign lane_aligned_rdata = rdata >> {saved_addr[1:0], 3'b000};

assign op_done = r_fire || b_fire;

always @(*) begin
    araddr    = effective_addr;
    arsize    = size;
    awaddr    = effective_addr;
    awsize    = size;
    wdata     = 32'b0;
    wstrb     = 4'b0;
    load_data = 32'b0;

    case (size)
        `MEM_BYTE: begin
            wdata = {24'b0, store_data[7:0]} <<
                    {effective_addr[1:0], 3'b000};
            wstrb = 4'b0001 << effective_addr[1:0];
        end
        `MEM_HALF: begin
            wdata = {16'b0, store_data[15:0]} <<
                    {effective_addr[1:0], 3'b000};
            wstrb = 4'b0011 << effective_addr[1:0];
        end
        default: begin
            wdata = store_data;
            wstrb = 4'b1111;
        end
    endcase

    if (state == LSU_READ_RESP) begin
        araddr = saved_addr;
        arsize = saved_size;
        if (rvalid) begin
            case (saved_size)
                `MEM_BYTE: begin
                    load_data = saved_unsigned
                              ? {24'b0, lane_aligned_rdata[7:0]}
                              : {{24{lane_aligned_rdata[7]}},
                                 lane_aligned_rdata[7:0]};
                end
                `MEM_HALF: begin
                    load_data = saved_unsigned
                              ? {16'b0, lane_aligned_rdata[15:0]}
                              : {{16{lane_aligned_rdata[15]}},
                                 lane_aligned_rdata[15:0]};
                end
                default: begin
                    load_data = lane_aligned_rdata;
                end
            endcase
        end
    end
    else if ((state == LSU_WRITE_REQ) || (state == LSU_WRITE_RESP)) begin
        awaddr = saved_addr;
        awsize = saved_size;
        wdata  = saved_wdata;
        wstrb  = saved_wstrb;
    end
end

always @(posedge clk or posedge rst) begin
    if (rst) begin
        state          <= LSU_IDLE;
        saved_size     <= `MEM_WORD;
        saved_unsigned <= 1'b0;
        saved_addr     <= 32'b0;
        saved_wdata    <= 32'b0;
        saved_wstrb    <= 4'b0;
        aw_pending     <= 1'b0;
        w_pending      <= 1'b0;
    end
    else begin
        case (state)
            LSU_IDLE: begin
                if (ar_fire) begin
                    state          <= LSU_READ_RESP;
                    saved_size     <= size;
                    saved_unsigned <= load_unsigned;
                    saved_addr     <= effective_addr;
                end
                else if (aw_fire || w_fire) begin
                    saved_size  <= size;
                    saved_addr  <= effective_addr;
                    saved_wdata <= wdata;
                    saved_wstrb <= wstrb;
                    aw_pending  <= !aw_fire;
                    w_pending   <= !w_fire;
                    if (aw_fire && w_fire)
                        state <= LSU_WRITE_RESP;
                    else
                        state <= LSU_WRITE_REQ;
                end
            end

            LSU_READ_RESP: begin
                if (r_fire)
                    state <= LSU_IDLE;
            end

            LSU_WRITE_REQ: begin
                if (aw_fire)
                    aw_pending <= 1'b0;
                if (w_fire)
                    w_pending <= 1'b0;
                if ((!aw_pending || aw_fire) && (!w_pending || w_fire))
                    state <= LSU_WRITE_RESP;
            end

            LSU_WRITE_RESP: begin
                if (b_fire)
                    state <= LSU_IDLE;
            end

            default: begin
                state <= LSU_IDLE;
            end
        endcase
    end
end

endmodule
