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

// ============================
// VGA 控制器模块
// ============================
module vga_ctrl(
    input        pclk,
    input        reset,
    input [23:0] vga_data,
    output [9:0] h_addr,
    output [9:0] v_addr,
    output       hsync,
    output       vsync,
    output       valid,
    output [7:0] vga_r,
    output [7:0] vga_g,
    output [7:0] vga_b
);

parameter h_frontporch = 96;
parameter h_active    = 144;
parameter h_backporch = 784;
parameter h_total     = 800;

parameter v_frontporch = 2;
parameter v_active    = 35;
parameter v_backporch = 515;
parameter v_total     = 525;

reg [9:0] x_cnt;
reg [9:0] y_cnt;
wire h_valid, v_valid;

// 像素计数器
always @(posedge pclk) begin
    if(reset) begin
        x_cnt <= 1;
        y_cnt <= 1;
    end else begin
        if(x_cnt == h_total) begin
            x_cnt <= 1;
            if(y_cnt == v_total) y_cnt <= 1;
            else y_cnt <= y_cnt + 1;
        end else x_cnt <= x_cnt + 1;
    end
end

// 同步信号
assign hsync = (x_cnt > h_frontporch);
assign vsync = (y_cnt > v_frontporch);

// 消隐信号
assign h_valid = (x_cnt > h_active) & (x_cnt <= h_backporch);
assign v_valid = (y_cnt > v_active) & (y_cnt <= v_backporch);
assign valid   = h_valid & v_valid;

// 有效像素地址
assign h_addr = h_valid ? (x_cnt - 10'd145) : 10'd0;
assign v_addr = v_valid ? (y_cnt - 10'd36) : 10'd0;

// 输出颜色
assign vga_r = vga_data[23:16];
assign vga_g = vga_data[15:8];
assign vga_b = vga_data[7:0];

endmodule
