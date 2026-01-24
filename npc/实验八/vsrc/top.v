// top.v
// NVBoard VGA 顶层模块
// 显示全屏红色
/* verilator lint_off UNUSED */
module top(
    input        clk,       // NVBoard 时钟
    input        rst,       // 复位，高有效
    output [7:0] VGA_R,
    output [7:0] VGA_G,
    output [7:0] VGA_B,
    output       VGA_HSYNC,
    output       VGA_VSYNC,
    output       VGA_BLANK_N
);

// 全屏显示红色
wire [23:0] vga_data;
assign vga_data = 24'hFF0000; // 红色

// VGA_BLANK_N 拉高，全屏有效
assign VGA_BLANK_N = 1'b1;

// dummy 信号防止空绑定警告
wire [9:0] dummy_h, dummy_v;
wire       dummy_valid;

vga_ctrl u_vga(
    .pclk(clk),
    .reset(rst),
    .vga_data(vga_data),
    .h_addr(dummy_h),
    .v_addr(dummy_v),
    .hsync(VGA_HSYNC),
    .vsync(VGA_VSYNC),
    .valid(dummy_valid),
    .vga_r(VGA_R),
    .vga_g(VGA_G),
    .vga_b(VGA_B)
);

endmodule
