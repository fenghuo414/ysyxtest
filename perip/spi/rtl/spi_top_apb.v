// define this macro to enable fast behavior simulation
// for flash by skipping SPI transfers
//`define FAST_FLASH

module spi_top_apb #(
  parameter flash_addr_start = 32'h30000000,
  parameter flash_addr_end   = 32'h3fffffff,
  parameter spi_ss_num       = 8
) (
  input         clock,
  input         reset,
  input  [31:0] in_paddr,
  input         in_psel,
  input         in_penable,
  input  [2:0]  in_pprot,
  input         in_pwrite,
  input  [31:0] in_pwdata,
  input  [3:0]  in_pstrb,
  output        in_pready,
  output [31:0] in_prdata,
  output        in_pslverr,

  output                  spi_sck,
  output [spi_ss_num-1:0] spi_ss,
  output                  spi_mosi,
  input                   spi_miso,
  output                  spi_irq_out
);

`ifdef FAST_FLASH

wire [31:0] data;
parameter invalid_cmd = 8'h0;
flash_cmd flash_cmd_i(
  .clock(clock),
  .valid(in_psel && !in_penable),
  .cmd(in_pwrite ? invalid_cmd : 8'h03),
  .addr({8'b0, in_paddr[23:2], 2'b0}),
  .data(data)
);
assign spi_sck    = 1'b0;
assign spi_ss     = 8'b0;
assign spi_mosi   = 1'b1;
assign spi_irq_out= 1'b0;
assign in_pslverr = 1'b0;
assign in_pready  = in_penable && in_psel && !in_pwrite;
assign in_prdata  = data[31:0];

`else


localparam [4:0] SPI_TX0_ADDR  = 5'h00;
localparam [4:0] SPI_TX1_ADDR  = 5'h04;
localparam [4:0] SPI_CTRL_ADDR = 5'h10;
localparam [4:0] SPI_DIV_ADDR  = 5'h14;
localparam [4:0] SPI_SS_ADDR   = 5'h18;

localparam [31:0] XIP_CTRL_CONFIG = 32'h0000_3440;
localparam [31:0] XIP_CTRL_START  = 32'h0000_3540;

localparam [3:0] XIP_IDLE        = 4'd0;
localparam [3:0] XIP_WRITE_TX0   = 4'd1;
localparam [3:0] XIP_WRITE_TX1   = 4'd2;
localparam [3:0] XIP_WRITE_DIV   = 4'd3;
localparam [3:0] XIP_WRITE_SS    = 4'd4;
localparam [3:0] XIP_WRITE_CTRL  = 4'd5;
localparam [3:0] XIP_START       = 4'd6;
localparam [3:0] XIP_WAIT_IRQ    = 4'd7;
localparam [3:0] XIP_READ_RX0    = 4'd8;
localparam [3:0] XIP_RESPONSE    = 4'd9;

wire is_xip_addr = (in_paddr >= flash_addr_start) &&
                   (in_paddr <= flash_addr_end);

reg  [3:0]  xip_state;
reg  [31:0] xip_addr;
reg  [31:0] xip_rdata;
reg         xip_error;


reg  [4:0]  wb_addr;
reg  [31:0] wb_wdata;
reg  [3:0]  wb_sel;
reg         wb_we;
reg         wb_stb;
reg         wb_cyc;
wire [31:0] wb_rdata;
wire        wb_ack;
wire        wb_err;

always @(*) begin

  wb_addr  = in_paddr[4:0];
  wb_wdata = in_pwdata;
  wb_sel   = in_pstrb;
  wb_we    = in_pwrite;
  wb_stb   = in_psel && !is_xip_addr;
  wb_cyc   = in_penable && !is_xip_addr;


  if ((xip_state != XIP_IDLE) && (xip_state != XIP_RESPONSE)) begin
    wb_addr  = SPI_TX0_ADDR;
    wb_wdata = 32'b0;
    wb_sel   = 4'b1111;
    wb_we    = 1'b1;
    wb_stb   = 1'b1;
    wb_cyc   = 1'b1;

    case (xip_state)
      XIP_WRITE_TX0: begin
        wb_addr  = SPI_TX0_ADDR;
        wb_wdata = 32'b0;
      end

      XIP_WRITE_TX1: begin
        wb_addr  = SPI_TX1_ADDR;
        wb_wdata = {8'h03, xip_addr[23:2], 2'b00};
      end

      XIP_WRITE_DIV: begin
        wb_addr  = SPI_DIV_ADDR;
        wb_wdata = 32'b0;
      end

      XIP_WRITE_SS: begin
        wb_addr  = SPI_SS_ADDR;
        wb_wdata = 32'h0000_0001;  
      end

      XIP_WRITE_CTRL: begin
        wb_addr  = SPI_CTRL_ADDR;
        wb_wdata = XIP_CTRL_CONFIG;
      end

      XIP_START: begin
        wb_addr  = SPI_CTRL_ADDR;
        wb_wdata = XIP_CTRL_START;
      end

      XIP_WAIT_IRQ: begin

        wb_we   = 1'b0;
        wb_stb = 1'b0;
        wb_cyc = 1'b0;
      end

      XIP_READ_RX0: begin
        wb_addr = SPI_TX0_ADDR;
        wb_we   = 1'b0;
      end

      default: begin
        wb_stb = 1'b0;
        wb_cyc = 1'b0;
      end
    endcase
  end
end

always @(posedge clock or posedge reset) begin
  if (reset) begin
    xip_state <= XIP_IDLE;
    xip_addr  <= 32'b0;
    xip_rdata <= 32'b0;
    xip_error <= 1'b0;
  end
  else begin
    case (xip_state)
      XIP_IDLE: begin
        if (in_psel && !in_penable && is_xip_addr) begin
          xip_addr  <= in_paddr;
          xip_error <= in_pwrite;
          if (in_pwrite)
            xip_state <= XIP_RESPONSE;
          else
            xip_state <= XIP_WRITE_TX0;
        end
      end

      XIP_WRITE_TX0: begin
        if (wb_ack)
          xip_state <= XIP_WRITE_TX1;
      end

      XIP_WRITE_TX1: begin
        if (wb_ack)
          xip_state <= XIP_WRITE_DIV;
      end

      XIP_WRITE_DIV: begin
        if (wb_ack)
          xip_state <= XIP_WRITE_SS;
      end

      XIP_WRITE_SS: begin
        if (wb_ack)
          xip_state <= XIP_WRITE_CTRL;
      end

      XIP_WRITE_CTRL: begin
        if (wb_ack)
          xip_state <= XIP_START;
      end

      XIP_START: begin
        if (wb_ack)
          xip_state <= XIP_WAIT_IRQ;
      end

      XIP_WAIT_IRQ: begin
        if (spi_irq_out)
          xip_state <= XIP_READ_RX0;
      end

      XIP_READ_RX0: begin
        if (wb_ack) begin
          xip_rdata <= {wb_rdata[7:0], wb_rdata[15:8],  wb_rdata[23:16], wb_rdata[31:24]};
          xip_state <= XIP_RESPONSE;
        end
      end

      XIP_RESPONSE: begin
        if (in_psel && in_penable)
          xip_state <= XIP_IDLE;
      end

      default: begin
        xip_state <= XIP_IDLE;
        xip_error <= 1'b0;
      end
    endcase
  end
end

assign in_pready  = is_xip_addr ?
                    (in_psel && in_penable && (xip_state == XIP_RESPONSE)) :
                    wb_ack;
assign in_prdata  = is_xip_addr ? xip_rdata : wb_rdata;
assign in_pslverr = is_xip_addr ? xip_error : wb_err;

spi_top u0_spi_top (
  .wb_clk_i(clock),
  .wb_rst_i(reset),
  .wb_adr_i(wb_addr),
  .wb_dat_i(wb_wdata),
  .wb_dat_o(wb_rdata),
  .wb_sel_i(wb_sel),
  .wb_we_i (wb_we),
  .wb_stb_i(wb_stb),
  .wb_cyc_i(wb_cyc),
  .wb_ack_o(wb_ack),
  .wb_err_o(wb_err),
  .wb_int_o(spi_irq_out),

  .ss_pad_o(spi_ss),
  .sclk_pad_o(spi_sck),
  .mosi_pad_o(spi_mosi),
  .miso_pad_i(spi_miso)
);

`endif // FAST_FLASH

endmodule
