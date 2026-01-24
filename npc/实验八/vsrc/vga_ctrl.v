// vga_ctrl.v
// VGA 控制器 640x480 @ 60Hz
// 输出 RGB、HSYNC、VSYNC 和有效显示区域
/* verilator lint_off UNUSED */
module vga_ctrl (
    input        pclk,       // VGA 像素时钟，25MHz
    input        reset,      // 高有效复位
    input [23:0] vga_data,   // 输入像素颜色，24bit
    output [9:0] h_addr,     // 当前像素列坐标
    output [9:0] v_addr,     // 当前像素行坐标
    output       hsync,      // 行同步信号
    output       vsync,      // 帧同步信号
    output       valid,      // 有效显示区域
    output [7:0] vga_r,      // VGA 红色信号
    output [7:0] vga_g,      // VGA 绿色信号
    output [7:0] vga_b       // VGA 蓝色信号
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
wire h_valid;
wire v_valid;

// 行列计数器
always @(posedge pclk) begin
    if(reset) begin
        x_cnt <= 1;
        y_cnt <= 1;
    end else begin
        if(x_cnt == h_total) begin
            x_cnt <= 1;
            if(y_cnt == v_total)
                y_cnt <= 1;
            else
                y_cnt <= y_cnt + 1;
        end else x_cnt <= x_cnt + 1;
    end
end

// 生成同步信号
assign hsync = ~(x_cnt < h_frontporch);  // 低有效
assign vsync = ~(y_cnt < v_frontporch);  // 低有效

// 有效显示区域
assign h_valid = (x_cnt >= h_active) && (x_cnt < h_backporch);
assign v_valid = (y_cnt >= v_active) && (y_cnt < v_backporch);
assign valid   = h_valid & v_valid;

// 输出当前有效像素坐标
assign h_addr = h_valid ? (x_cnt - h_active) : 10'd0;
assign v_addr = v_valid ? (y_cnt - v_active) : 10'd0;

// 输出颜色
assign {vga_r, vga_g, vga_b} = vga_data;

endmodule
