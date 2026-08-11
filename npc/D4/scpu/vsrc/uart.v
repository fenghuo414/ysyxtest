`include "cpu_defs.vh"

module uart (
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

reg [7:0]  tx_data_reg;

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
wire [31:0] write_addr;
wire [31:0] write_data;
wire [3:0]  write_strb;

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
assign write_addr = aw_fire ? awaddr : awaddr_reg;
assign write_data = w_fire ? wdata : wdata_reg;
assign write_strb = w_fire ? wstrb : wstrb_reg;

always @(posedge clk or posedge rst) begin
    if (rst) begin
        tx_data_reg   <= 8'b0;
        rvalid_reg    <= 1'b0;
        rdata_reg     <= 32'b0;
        rresp_reg     <= `AXI_RESP_OKAY;
        aw_hold_valid <= 1'b0;
        awaddr_reg    <= 32'b0;
        w_hold_valid  <= 1'b0;
        wdata_reg     <= 32'b0;
        wstrb_reg     <= 4'b0;
        bvalid_reg    <= 1'b0;
        bresp_reg     <= `AXI_RESP_OKAY;
    end
    else begin
        if (r_fire)
            rvalid_reg <= 1'b0;

        if (ar_fire) begin
            if ((araddr & 32'hffff_fffc) == `UART_ADDR) begin
                rdata_reg <= {24'b0, tx_data_reg};
                rresp_reg <= `AXI_RESP_OKAY;
            end
            else begin
                rdata_reg <= 32'b0;
                rresp_reg <= `AXI_RESP_SLVERR;
            end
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
            if (((write_addr & 32'hffff_fffc) == `UART_ADDR) && write_strb[0]) begin
                tx_data_reg <= write_data[7:0];
                $write("%c", write_data[7:0]);
                bresp_reg <= `AXI_RESP_OKAY;
            end
            else if ((write_addr & 32'hffff_fffc) == `UART_ADDR) begin
                bresp_reg <= `AXI_RESP_OKAY;
            end
            else begin
                bresp_reg <= `AXI_RESP_SLVERR;
            end

            aw_hold_valid <= 1'b0;
            w_hold_valid  <= 1'b0;
            bvalid_reg    <= 1'b1;
        end
    end
end

endmodule
