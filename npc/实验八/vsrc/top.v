// file: vga_demo.v
// NVBoard VGA 简单显示示例
// 显示全屏红色，支持仿真验证

module top(
    input        clk,      // NVBoard主时钟，假设50MHz
    input        rst,      // 复位，高有效
    output [7:0] vga_r,    // VGA 红
    output [7:0] vga_g,    // VGA 绿
    output [7:0] vga_b,    // VGA 蓝
    output       vga_hs,   // VGA 行同步
    output       vga_vs    // VGA 帧同步
);

    // ----------------------------
    // VGA 参数（640x480 @60Hz）
    // ----------------------------
    parameter H_TOTAL  = 800;
    parameter H_SYNC   = 96;
    parameter H_BACK   = 144;
    parameter H_ACTIVE = 784;  // H_BACK + 640

    parameter V_TOTAL  = 525;
    parameter V_SYNC   = 2;
    parameter V_BACK   = 35;
    parameter V_ACTIVE = 515;  // V_BACK + 480

    // ----------------------------
    // 像素计数器
    // ----------------------------
    reg [9:0] x_cnt;
    reg [9:0] y_cnt;

    // 行计数器
    always @(posedge clk or posedge rst) begin
        if (rst)
            x_cnt <= 0;
        else if (x_cnt == H_TOTAL - 1)
            x_cnt <= 0;
        else
            x_cnt <= x_cnt + 1;
    end

    // 列计数器
    always @(posedge clk or posedge rst) begin
        if (rst)
            y_cnt <= 0;
        else if (x_cnt == H_TOTAL - 1) begin
            if (y_cnt == V_TOTAL - 1)
                y_cnt <= 0;
            else
                y_cnt <= y_cnt + 1;
        end
    end

    // ----------------------------
    // 生成同步信号
    // ----------------------------
    assign vga_hs = ~(x_cnt < H_SYNC); // 行同步，低有效
    assign vga_vs = ~(y_cnt < V_SYNC); // 帧同步，低有效

    // ----------------------------
    // 有效显示区域
    // ----------------------------
    wire valid_h = (x_cnt >= H_BACK) && (x_cnt < H_ACTIVE);
    wire valid_v = (y_cnt >= V_BACK) && (y_cnt < V_ACTIVE);
    wire valid = valid_h & valid_v;

    // ----------------------------
    // 输出颜色（全屏红色）
    // ----------------------------
    assign vga_r = valid ? 8'hFF : 8'h00;
    assign vga_g = 8'h00;
    assign vga_b = 8'h00;

endmodule
