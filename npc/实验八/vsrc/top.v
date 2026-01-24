// top.v1
// NVBoard VGA 全屏红色显示，避免 Verilator 警告
/* verilator lint_off UNUSEDSIGNAL */

module top(
    input        clk,         // NVBoard 主时钟
    input        rst,         // 复位，高有效
    output [7:0] VGA_R,
    output [7:0] VGA_G,
    output [7:0] VGA_B,
    output       VGA_HSYNC,
    output       VGA_VSYNC,
    output       VGA_BLANK_N
);

wire [9:0] h_addr;
wire [9:0] v_addr;
wire valid;

// 实例化 VGA 控制器
vga_ctrl u_vga(
    .pclk(clk),
    .reset(rst),
    .vga_data({8'hFF, 8'h00, 8'h00}), // 全屏红色
    .h_addr(h_addr),
    .v_addr(v_addr),
    .hsync(VGA_HSYNC),
    .vsync(VGA_VSYNC),
    .valid(valid),
    .vga_r(VGA_R),
    .vga_g(VGA_G),
    .vga_b(VGA_B)
);

// NVBoard 消隐控制，避免 UNDRIVEN 警告
assign VGA_BLANK_N = valid;

endmodule
