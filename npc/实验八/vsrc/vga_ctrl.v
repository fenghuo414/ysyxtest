// vga_ctrl.v


module vga_ctrl (
    input        pclk,
    input        reset,
    input [23:0] vga_data,
    /* verilator lint_off UNUSEDSIGNAL */
    output [9:0] h_addr,
    output [9:0] v_addr,
    /* verilator lint_on UNUSEDSIGNAL */
    output       hsync,
    output       vsync,
    output       valid,
    output [7:0] vga_r,
    output [7:0] vga_g,
    output [7:0] vga_b
);

parameter H_FRONT  = 96;
parameter H_ACTIVE = 144;
parameter H_BACK   = 784;
parameter H_TOTAL  = 800;

parameter V_FRONT  = 2;
parameter V_ACTIVE = 35;
parameter V_BACK   = 515;
parameter V_TOTAL  = 525;

reg [9:0] x_cnt;
reg [9:0] y_cnt;

wire h_valid = (x_cnt >= H_ACTIVE) && (x_cnt < H_BACK);
wire v_valid = (y_cnt >= V_ACTIVE) && (y_cnt < V_BACK);

// 像素计数器
always @(posedge pclk or posedge reset) begin
    if(reset) begin
        x_cnt <= 0;
        y_cnt <= 0;
    end else begin
        if(x_cnt == H_TOTAL - 1) begin
            x_cnt <= 0;
            if(y_cnt == V_TOTAL - 1)
                y_cnt <= 0;
            else
                y_cnt <= y_cnt + 1;
        end else
            x_cnt <= x_cnt + 1;
    end
end

// 同步信号
assign hsync = ~(x_cnt < H_FRONT);
assign vsync = ~(y_cnt < V_FRONT);

// 有效显示
assign valid = h_valid & v_valid;

// 当前有效像素地址
assign h_addr = h_valid ? (x_cnt - H_ACTIVE) : 0;
assign v_addr = v_valid ? (y_cnt - V_ACTIVE) : 0;

// 输出颜色
assign vga_r = vga_data[23:16];
assign vga_g = vga_data[15:8];
assign vga_b = vga_data[7:0];

endmodule
