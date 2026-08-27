`include "cpu_defs.vh"

module memory(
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

import "DPI-C" function int pmem_read(input int addr, input byte rmask);
import "DPI-C" function void pmem_write(input int waddr, input int wdata, input byte wstrb);

reg        rvalid_reg;
reg [31:0] rdata_reg;
reg [1:0]  rresp_reg;

reg        aw_hold_valid;
reg [31:0] awaddr_reg;
reg        w_hold_valid;
reg [31:0] wdata_reg;
reg [3:0]  wstrb_reg;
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

assign write_fire = !bvalid_reg && (aw_hold_valid || aw_fire) && (w_hold_valid || w_fire);

always @(posedge clk or posedge rst) begin
    if (rst) begin
        rvalid_reg    <= 1'b0;
        rdata_reg     <= 32'b0;
        rresp_reg     <= 2'b00;
        aw_hold_valid <= 1'b0;
        awaddr_reg    <= 32'b0;
        w_hold_valid  <= 1'b0;
        wdata_reg     <= 32'b0;
        wstrb_reg     <= 4'b0;
        bvalid_reg    <= 1'b0;
        bresp_reg     <= 2'b00;
    end
    else begin
        if (r_fire)
            rvalid_reg <= 1'b0;
        if (ar_fire) begin
            case (arsize)
                `MEM_BYTE: rdata_reg <= pmem_read(araddr, 4'b0001);
                `MEM_HALF: rdata_reg <= pmem_read(araddr, 4'b0011);
                default:   rdata_reg <= pmem_read(araddr, 4'b1111);
            endcase
            rresp_reg  <= 2'b00;
            rvalid_reg <= 1'b1;
        end

        if (b_fire)
            bvalid_reg <= 1'b0;

        if (aw_fire) begin
            awaddr_reg    <= awaddr;
            aw_hold_valid <= 1'b1;
        end

        if (w_fire) begin
            wdata_reg    <= wdata;
            wstrb_reg    <= wstrb;
            w_hold_valid <= 1'b1;
        end

        if (write_fire) begin
            pmem_write(  aw_fire ? awaddr : awaddr_reg, w_fire ? wdata : wdata_reg, w_fire ? wstrb : wstrb_reg );
            aw_hold_valid <= 1'b0;
            w_hold_valid  <= 1'b0;
            bresp_reg     <= 2'b00;
            bvalid_reg    <= 1'b1;
        end
    end
end

endmodule
