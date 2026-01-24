// file: top.v1
// NVBoard VGA 顶层模块示例：显示全屏红色

module top(
    // NVBoard 主时钟输入
    input        clk,       

    // VGA 输出
    output [7:0] VGA_R,
    output [7:0] VGA_G,
    output [7:0] VGA_B,
    output       VGA_HSYNC,
    output       VGA_VSYNC,
    output       VGA_BLANK_N
);
wire [9:0] dummy_h;
wire [9:0] dummy_v;

vga_ctrl u_vga(
    .pclk(clk),
    .reset(1'b0),
    .vga_data({8'hFF,8'h00,8'h00}),
    .h_addr(dummy_h),
    .v_addr(dummy_v),
    .hsync(VGA_HSYNC),
    .vsync(VGA_VSYNC),
    .valid(valid),
    .vga_r(vga_r),
    .vga_g(vga_g),
    .vga_b(vga_b)
);

    // ----------------------------
    // VGA 控制器参数
    // ----------------------------
    wire [7:0] vga_r, vga_g, vga_b;
    wire valid;

    // ----------------------------
    // VGA 控制器实例
    // ----------------------------
    vga_ctrl u_vga(
        .pclk(clk),                 // 25MHz 或 50MHz 时钟
        .reset(1'b0),               // NVBoard 无复位可以拉低
        .vga_data({8'hFF,8'h00,8'h00}),  // 全屏红色
        .h_addr(), 
        .v_addr(),
        .hsync(VGA_HSYNC),
        .vsync(VGA_VSYNC),
        .valid(valid),
        .vga_r(vga_r),
        .vga_g(vga_g),
        .vga_b(vga_b)
    );

    // ----------------------------
    // 将有效信号与 RGB 输出绑定到 NVBoard
    // ----------------------------
    assign VGA_R       = valid ? vga_r : 8'h00;
    assign VGA_G       = valid ? vga_g : 8'h00;
    assign VGA_B       = valid ? vga_b : 8'h00;
    assign VGA_BLANK_N = valid;

endmodule
