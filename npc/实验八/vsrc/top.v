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
    .vga_data(vga_data),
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

wire [23:0] vga_data;

// 从 resource/picture.hex 中读取像素数据，地址映射 {h_addr, v_addr[8:0]}
vmem my_vmem(
    .h_addr(h_addr),
    .v_addr(v_addr[8:0]),
    .vga_data(vga_data)
);

endmodule

/* verilator lint_off DECLFILENAME */
module vmem(
    input [9:0] h_addr,
    input [8:0] v_addr,
    output [23:0] vga_data
);

reg [23:0] vga_mem [524287:0];

initial begin
    $readmemh("resource/picture.hex", vga_mem);
end

// use row-major indexing: address = v_addr * 640 + h_addr
wire [18:0] vmem_addr;
assign vmem_addr = (v_addr * 10'd640) + {9'b0, h_addr};
assign vga_data = vga_mem[vmem_addr];

endmodule
/* verilator lint_on DECLFILENAME */
