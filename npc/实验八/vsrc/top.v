/* verilator lint_on PINCONNECTEMPTY */
/* verilator lint_on UNUSEDSIGNAL */

module top(
    input        clk,       // NVBoard 主时钟
    input        rst,       // NVBoard 复位，高有效
    output [7:0] VGA_R,
    output [7:0] VGA_G,
    output [7:0] VGA_B,
    output       VGA_HSYNC,
    output       VGA_VSYNC,
    output       VGA_BLANK_N
);

   /* verilator lint_off UNUSEDSIGNAL */
    wire [9:0] dummy_h, dummy_v;
    wire       dummy_valid;
    /* verilator lint_on UNUSEDSIGNAL */
    // VGA 控制器实例
    vga_ctrl u_vga(
        .pclk(clk),
        .reset(rst),
        .vga_data({8'hFF, 8'h00, 8'h00}),  // 红色
        .h_addr(dummy_h),
        .v_addr(dummy_v),
        .hsync(VGA_HSYNC),
        .vsync(VGA_VSYNC),
        .valid(dummy_valid),
        .vga_r(VGA_R),
        .vga_g(VGA_G),
        .vga_b(VGA_B)
    );

    // 显示有效区域使能
    assign VGA_BLANK_N = dummy_valid;

endmodule
