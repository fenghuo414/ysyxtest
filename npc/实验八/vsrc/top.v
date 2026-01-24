// vga_red_demo.v1 - NVBoard VGA 红屏示例，单文件实现

module top(
    // VGA 输出总线
    output [7:0] VGA_R,
    output [7:0] VGA_G,
    output [7:0] VGA_B,
    output       VGA_HSYNC,
    output       VGA_VSYNC,
    output       VGA_BLANK_N
);

    // ----------------------------
    // 常量颜色数据 (全屏红)
    // ----------------------------
    wire [23:0] vga_data = 24'hFF0000; // R=255, G=0, B=0

    // ----------------------------
    // VGA 控制器实例化
    // ----------------------------
    vga_ctrl u_vga(
        .pclk(1'b0),          // NVBoard 会自动提供时钟
        .reset(1'b0),         // NVBoard 默认不使用复位
        .vga_data(vga_data),
        .h_addr(), .v_addr(),
        .hsync(VGA_HSYNC),
        .vsync(VGA_VSYNC),
        .valid(),
        .vga_r(VGA_R),
        .vga_g(VGA_G),
        .vga_b(VGA_B)
    );

endmodule

