#include <nvboard.h>
#include "Vtop.h"   // 顶层 Verilog VGA 模块

static Vtop dut;  // 实例化顶层模块

// 绑定所有端口
void nvboard_bind_all_pins(Vtop* top) {
    

    // VGA 输出端口
    nvboard_bind_pin(&top->vga_r, 8, VGA_R0, VGA_R1, VGA_R2,
                                      VGA_R3, VGA_R4, VGA_R5,
                                      VGA_R6, VGA_R7);

    nvboard_bind_pin(&top->vga_g, 8, VGA_G0, VGA_G1, VGA_G2,
                                      VGA_G3, VGA_G4, VGA_G5,
                                      VGA_G6, VGA_G7);

    nvboard_bind_pin(&top->vga_b, 8, VGA_B0, VGA_B1, VGA_B2,
                                      VGA_B3, VGA_B4, VGA_B5,
                                      VGA_B6, VGA_B7);

    // VGA 同步信号
    nvboard_bind_pin(&top->vga_hs, 1, VGA_HSYNC);
    nvboard_bind_pin(&top->vga_vs, 1, VGA_VSYNC);

    nvboard_bind_pin(&top->clk, 1, NVBOARD_CLK);
    nvboard_bind_pin(&top->rst, 1, NVBOARD_RST);
}

// 单周期组合逻辑刷新
static void single_cycle() {
    dut.eval();
}

int main() {
    nvboard_init();               // 初始化 NVBoard
    nvboard_bind_all_pins(&dut);  // 绑定顶层 VGA 模块端口

    while (1) {
        nvboard_update();         // NVBoard 更新输入/仿真界面
        single_cycle();           // 执行顶层模块逻辑
    }
}
