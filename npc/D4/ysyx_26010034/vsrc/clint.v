`include "cpu_defs.vh"

module clint #(
    parameter [31:0] MTIME_LO_ADDR = `CLINT_MTIME_LO,
    parameter [31:0] MTIME_HI_ADDR = `CLINT_MTIME_HI
) (
    input  wire        clk,
    input  wire        rst,

    input  wire        arvalid,
    output wire        arready,
    input  wire [31:0] araddr,
    input  wire [1:0]  arsize,
    output wire        rvalid,
    input  wire        rready,
    output wire [31:0] rdata,
    output wire [1:0]  rresp,

    input  wire        awvalid,
    output wire        awready,
    input  wire [31:0] awaddr,
    input  wire [1:0]  awsize,
    input  wire        wvalid,
    output wire        wready,
    input  wire [31:0] wdata,
    input  wire [3:0]  wstrb,
    output wire        bvalid,
    input  wire        bready,
    output wire [1:0]  bresp
);

reg [63:0] mtime;
reg [63:0] mtime_snapshot;
reg        snapshot_valid;

reg        rvalid_reg;
reg [31:0] rdata_reg;
reg [1:0]  rresp_reg;

reg        aw_hold_valid;
reg        w_hold_valid;
reg        bvalid_reg;
reg [1:0]  bresp_reg;

wire ar_fire;
wire r_fire;
wire aw_fire;
wire w_fire;
wire b_fire;
wire write_fire;

assign arready = !rvalid_reg;
assign rvalid  = rvalid_reg;
assign rdata   = rdata_reg;
assign rresp   = rresp_reg;

assign awready = !aw_hold_valid && !bvalid_reg;
assign wready  = !w_hold_valid && !bvalid_reg;
assign bvalid  = bvalid_reg;
assign bresp   = bresp_reg;

assign ar_fire = arvalid && arready;
assign r_fire  = rvalid && rready;
assign aw_fire = awvalid && awready;
assign w_fire  = wvalid && wready;
assign b_fire  = bvalid && bready;

assign write_fire = !bvalid_reg &&
                    (aw_hold_valid || aw_fire) &&
                    (w_hold_valid || w_fire);

always @(posedge clk or posedge rst) begin
    if (rst) begin
        mtime          <= 64'b0;
        mtime_snapshot <= 64'b0;
        snapshot_valid <= 1'b0;
        rvalid_reg     <= 1'b0;
        rdata_reg      <= 32'b0;
        rresp_reg      <= `AXI_RESP_OKAY;
        aw_hold_valid  <= 1'b0;
        w_hold_valid   <= 1'b0;
        bvalid_reg     <= 1'b0;
        bresp_reg      <= `AXI_RESP_SLVERR;
    end
    else begin
        mtime <= mtime + 64'd1;

        if (r_fire)
            rvalid_reg <= 1'b0;

        if (ar_fire) begin
            case (araddr & 32'hffff_fffc)
                MTIME_LO_ADDR: begin
                    rdata_reg      <= mtime[31:0];
                    rresp_reg      <= `AXI_RESP_OKAY;
                    mtime_snapshot <= mtime;
                    snapshot_valid <= 1'b1;
                end

                MTIME_HI_ADDR: begin
                    rdata_reg      <= snapshot_valid ? mtime_snapshot[63:32] : mtime[63:32];
                    rresp_reg      <= `AXI_RESP_OKAY;
                    snapshot_valid <= 1'b0;
                end

                default: begin
                    rdata_reg <= 32'b0;
                    rresp_reg <= `AXI_RESP_SLVERR;
                end
            endcase
            rvalid_reg <= 1'b1;
        end

        if (b_fire)
            bvalid_reg <= 1'b0;

        if (aw_fire)
            aw_hold_valid <= 1'b1;

        if (w_fire)
            w_hold_valid <= 1'b1;

        if (write_fire) begin
            aw_hold_valid <= 1'b0;
            w_hold_valid  <= 1'b0;
            bresp_reg     <= `AXI_RESP_SLVERR;
            bvalid_reg    <= 1'b1;
        end
    end
end

endmodule
