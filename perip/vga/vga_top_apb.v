module vga_top_apb(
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

  output [7:0]  vga_r,
  output [7:0]  vga_g,
  output [7:0]  vga_b,
  output        vga_hsync,
  output        vga_vsync,
  output        vga_valid
);

  localparam integer SCREEN_WIDTH  = 640;
  localparam integer SCREEN_HEIGHT = 480;
  localparam integer PIXEL_COUNT   = SCREEN_WIDTH * SCREEN_HEIGHT;

  localparam [31:0] FB_BASE  = 32'h21000000;
  localparam [31:0] FB_BYTES = 32'd1228800;

  localparam [9:0] H_SYNC_END     = 10'd96;
  localparam [9:0] H_ACTIVE_START = 10'd144;
  localparam [9:0] H_ACTIVE_END   = 10'd784;
  localparam [9:0] H_LAST         = 10'd799;

  localparam [9:0] V_SYNC_END     = 10'd2;
  localparam [9:0] V_ACTIVE_START = 10'd35;
  localparam [9:0] V_ACTIVE_END   = 10'd515;
  localparam [9:0] V_LAST         = 10'd524;

  reg [31:0] framebuffer [0:PIXEL_COUNT-1];

  wire [31:0] fb_offset;
  wire [18:0] cpu_index;
  wire        fb_addr_valid;
  wire        apb_write;

  assign fb_offset = in_paddr - FB_BASE;
  assign cpu_index = fb_offset[20:2];
  assign fb_addr_valid =(in_paddr >= FB_BASE) &&(fb_offset < FB_BYTES);
  assign apb_write =in_psel &&in_penable &&in_pwrite;

  assign in_pready  = 1'b1;
  assign in_pslverr = 1'b0;

  assign in_prdata =(in_psel && !in_pwrite && fb_addr_valid)? framebuffer[cpu_index]: 32'h00000000;

  always @(posedge clock) begin
    if (!reset && apb_write && fb_addr_valid) begin
      if (in_pstrb[0])
        framebuffer[cpu_index][7:0]<= in_pwdata[7:0];

      if (in_pstrb[1])
        framebuffer[cpu_index][15:8]<= in_pwdata[15:8];

      if (in_pstrb[2])
        framebuffer[cpu_index][23:16]<= in_pwdata[23:16];

      if (in_pstrb[3])
        framebuffer[cpu_index][31:24]<= in_pwdata[31:24];
    end
  end

  reg [9:0] x_cnt;
  reg [9:0] y_cnt;

  always @(posedge clock or posedge reset) begin
    if (reset) begin
      x_cnt <= 10'd0;
      y_cnt <= 10'd0;
    end
    else begin
      if (x_cnt == H_LAST) begin
        x_cnt <= 10'd0;

        if (y_cnt == V_LAST)
          y_cnt <= 10'd0;
        else
          y_cnt <= y_cnt + 10'd1;
      end
      else begin
        x_cnt <= x_cnt + 10'd1;
      end
    end
  end

  wire h_valid;
  wire v_valid;

  assign h_valid =(x_cnt >= H_ACTIVE_START) &&(x_cnt <  H_ACTIVE_END);
  assign v_valid =(y_cnt >= V_ACTIVE_START) &&(y_cnt <  V_ACTIVE_END);

  assign vga_hsync = ~(x_cnt < H_SYNC_END);
  assign vga_vsync = ~(y_cnt < V_SYNC_END);

  assign vga_valid = !reset && h_valid && v_valid;

  wire [9:0] h_addr;
  wire [9:0] v_addr;

  assign h_addr =h_valid ? (x_cnt - H_ACTIVE_START) : 10'd0;
  assign v_addr =v_valid ? (y_cnt - V_ACTIVE_START) : 10'd0;

  wire [18:0] scan_index;
  wire [31:0] pixel;

  assign scan_index =({9'd0, v_addr} * 19'd640) + {9'd0, h_addr};
  assign pixel =vga_valid? framebuffer[scan_index]: 32'h00000000;

  assign vga_r = pixel[23:16];
  assign vga_g = pixel[15:8];
  assign vga_b = pixel[7:0];

endmodule